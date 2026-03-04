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

/**
 * POST /api/execute
 * Ejecuta un comando en el backend C++
 */
app.post('/api/execute', async (req, res) => {
  const { command } = req.body;

  if (!command || typeof command !== 'string') {
    return res.status(400).json({
      success: false,
      message: 'Comando inválido'
    });
  }

  console.log(`\n[${new Date().toISOString()}] Ejecutando comando: ${command}`);

  try {
    // Ejecutar el comando en el backend C++
    const result = await executeCommand(command);
    
    console.log('[SUCCESS]', result.output);
    
    res.json({
      success: result.success,
      output: result.output,
      error: result.error
    });
  } catch (error) {
    console.error('[ERROR]', error.message);
    
    res.status(500).json({
      success: false,
      message: 'Error al ejecutar el comando',
      error: error.message
    });
  }
});

/**
 * POST /api/execute-file
 * Ejecuta comandos desde un archivo
 */
app.post('/api/execute-file', async (req, res) => {
  const { content } = req.body;

  if (!content || typeof content !== 'string') {
    return res.status(400).json({
      success: false,
      message: 'Contenido de archivo inválido'
    });
  }

  console.log(`\n[${new Date().toISOString()}] Ejecutando archivo de comandos`);

  try {
    const commands = content
      .split('\n')
      .map(line => line.trim())
      .filter(line => line && !line.startsWith('#'));

    const results = [];

    for (const command of commands) {
      console.log(`\nEjecutando: ${command}`);
      const result = await executeCommand(command);
      results.push({
        command,
        success: result.success,
        output: result.output,
        error: result.error
      });
    }

    const allSuccess = results.every(r => r.success);
    const combinedOutput = results
      .map(r => `> ${r.command}\n${r.output}${r.error ? '\n' + r.error : ''}`)
      .join('\n\n');

    res.json({
      success: allSuccess,
      output: combinedOutput,
      results
    });
  } catch (error) {
    console.error('[ERROR]', error.message);
    
    res.status(500).json({
      success: false,
      message: 'Error al ejecutar archivo de comandos',
      error: error.message
    });
  }
});

/**
 * GET /api/health
 * Verificar estado del servidor
 */
app.get('/api/health', (req, res) => {
  res.json({
    status: 'ok',
    timestamp: new Date().toISOString(),
    extreamfs: fs.existsSync(EXTREAMFS_PATH) ? 'available' : 'not found'
  });
});

/**
 * Ejecuta un comando en el backend C++
 * @param {string} command - Comando a ejecutar
 * @returns {Promise<{success: boolean, output: string, error: string}>}
 */
function executeCommand(command) {
  return new Promise((resolve, reject) => {
    // Ejecutar el programa C++
    const process = spawn(EXTREAMFS_PATH, [], {
      cwd: __dirname
    });

    let output = '';
    let error = '';

    // Capturar stdout
    process.stdout.on('data', (data) => {
      output += data.toString();
    });

    // Capturar stderr
    process.stderr.on('data', (data) => {
      error += data.toString();
    });

    // Cuando el proceso termina
    process.on('close', (code) => {
      resolve({
        success: code === 0 || output.includes('[SUCCESS]'),
        output: output.trim(),
        error: error.trim()
      });
    });

    // Si hay error al ejecutar
    process.on('error', (err) => {
      reject(new Error(`Error al ejecutar extreamfs: ${err.message}`));
    });

    // Enviar el comando al stdin y cerrar
    process.stdin.write(command + '\n');
    process.stdin.write('exit\n');
    process.stdin.end();
  });
}

// Iniciar servidor
app.listen(PORT, () => {
  console.log('==================================================');
  console.log('     ExtreamFS API Server                        ');
  console.log('==================================================');
  console.log(`Servidor ejecutándose en http://localhost:${PORT}`);
  console.log(`Backend C++ path: ${EXTREAMFS_PATH}`);
  console.log(`Backend C++ existe: ${fs.existsSync(EXTREAMFS_PATH) ? 'SÍ' : 'NO'}`);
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
