const express = require('express');
const cors = require('cors');
const { spawn } = require('child_process');
const path = require('path');
const fs = require('fs');

const app = express();
const PORT = 5000;

// Middleware
app.use(cors());
app.use(express.json());
app.use(express.urlencoded({ extended: true }));

// Ruta del ejecutable
const EXTREAMFS_PATH = path.join(__dirname, 'extreamfs');

// Verificar que el ejecutable existe
if (!fs.existsSync(EXTREAMFS_PATH)) {
  console.error('ERROR: No se encontró el ejecutable extreamfs');
  console.error('Por favor, ejecuta "make" para compilar el proyecto');
  process.exit(1);
}


app.post('/api/execute', async (req, res) => {
  const { command, commands, content } = req.body;

  // Normalizar a array de comandos
  let cmdList = [];

  if (Array.isArray(commands)) {
    cmdList = commands;
  } else if (typeof content === 'string') {
    cmdList = content
      .split('\n')
      .map(l => l.trim())
      .filter(l => l && !l.startsWith('#'));
  } else if (typeof command === 'string') {
    cmdList = [command];
  }

  if (cmdList.length === 0) {
    return res.status(400).json({ success: false, message: 'Sin comandos para ejecutar' });
  }

  console.log(`\n[${new Date().toISOString()}] Ejecutando ${cmdList.length} comando(s) en un proceso`);
  cmdList.forEach(c => console.log('  >', c));

  try {
    const result = await executeCommands(cmdList);
    res.json({ success: result.success, output: result.output, error: result.error });
  } catch (error) {
    console.error('[ERROR]', error.message);
    res.status(500).json({ success: false, message: 'Error al ejecutar comandos', error: error.message });
  }
});


app.post('/api/execute-file', async (req, res) => {
  const { content } = req.body;

  if (!content || typeof content !== 'string') {
    return res.status(400).json({ success: false, message: 'Contenido de archivo inválido' });
  }

  const cmdList = content
    .split('\n')
    .map(l => l.trim())
    .filter(l => l && !l.startsWith('#'));

  console.log(`\n[${new Date().toISOString()}] Ejecutando script con ${cmdList.length} comandos`);

  try {
    const result = await executeCommands(cmdList);
    res.json({ success: result.success, output: result.output, error: result.error });
  } catch (error) {
    console.error('[ERROR]', error.message);
    res.status(500).json({ success: false, message: 'Error al ejecutar script', error: error.message });
  }
});

app.get('/api/health', (req, res) => {
  res.json({
    status: 'ok',
    timestamp: new Date().toISOString(),
    extreamfs: fs.existsSync(EXTREAMFS_PATH) ? 'available' : 'not found',
    processAlive: persistentProc !== null,
    queueLength: requestQueue.length
  });
});




const END_MARKER = '===EXTREAMFS_END===';

let persistentProc  = null;   // proceso extreamfs activo
let stdoutBuf       = '';     // acumulador de stdout
let activeReq       = null;   // request procesando actualmente
let requestQueue    = [];     // cola de requests pendientes

function startPersistentProcess() {
  console.log('[extreamfs] Iniciando proceso persistente...');
  persistentProc = spawn(EXTREAMFS_PATH, [], { cwd: __dirname });

  persistentProc.stdout.on('data', (chunk) => {
    stdoutBuf += chunk.toString();
    tryResolveActive();
  });

  persistentProc.stderr.on('data', (chunk) => {
    if (activeReq) activeReq.stderrBuf += chunk.toString();
  });

  persistentProc.on('error', (err) => {
    console.error('[extreamfs] Error del proceso:', err.message);
    failActive(`Error del proceso extreamfs: ${err.message}`);
  });

  persistentProc.on('close', (code) => {
    console.warn(`[extreamfs] Proceso terminó (code=${code}), reiniciando en 500ms...`);
    persistentProc = null;
    stdoutBuf = '';
    failActive('Proceso extreamfs terminó inesperadamente');
    setTimeout(startPersistentProcess, 500);
  });

  
  dispatchNext();
}

function failActive(reason) {
  if (activeReq) {
    activeReq.reject(new Error(reason));
    activeReq = null;
  }
}

function tryResolveActive() {
  if (!activeReq) return;

  const idx = stdoutBuf.indexOf(END_MARKER);
  if (idx === -1) return;

  const output = stdoutBuf.substring(0, idx).trim();
  stdoutBuf = stdoutBuf.substring(idx + END_MARKER.length);
  if (stdoutBuf.startsWith('\n')) stdoutBuf = stdoutBuf.slice(1);

  const req = activeReq;
  activeReq = null;

  req.resolve({
    success: !output.includes('[ERROR]') || output.includes('[SUCCESS]'),
    output,
    error: req.stderrBuf
  });

  dispatchNext();
}

function dispatchNext() {
  if (activeReq || requestQueue.length === 0 || !persistentProc) return;

  activeReq = requestQueue.shift();
  for (const cmd of activeReq.cmdList) {
    persistentProc.stdin.write(cmd + '\n');
  }
  persistentProc.stdin.write('__end__\n');
}

/**
 * @param {string[]} cmdList
 */
function executeCommands(cmdList) {
  return new Promise((resolve, reject) => {
    requestQueue.push({ cmdList, resolve, reject, stderrBuf: '' });
    dispatchNext();
  });
}

startPersistentProcess();

// Iniciar servidor
app.listen(PORT, () => {
  console.log('==================================================');
  console.log('     ExtreamFS API Server                        ');
  console.log('==================================================');
  console.log(`Servidor ejecutándose en http://localhost:${PORT}`);
  console.log(`Backend C++ path: ${EXTREAMFS_PATH}`);
  console.log(`Backend C++ existe: ${fs.existsSync(EXTREAMFS_PATH) ? 'SÍ' : 'NO'}`);
  console.log(`Proceso extreamfs: PERSISTENTE RAM entre ejecuciones`);
  console.log('==================================================');
  console.log('\nEndpoints disponibles:');
  console.log('  POST /api/execute       - Ejecutar un comando');
  console.log('  POST /api/execute-file  - Ejecutar archivo de comandos');
  console.log('  GET  /api/health        - Verificar estado del servidor');
  console.log('\nPresiona Ctrl+C para detener el servidor');
  console.log('==================================================\n');
});

// Manejo de errores no capturados
process.on('uncaughtException', (error) => {
  console.error('Error no capturado:', error);
});

process.on('unhandledRejection', (reason, promise) => {
  console.error('Promesa rechazada no manejada:', reason);
});
