import React, { useState, useRef } from 'react';
import './App.css';
import CommandInput from './components/CommandInput';
import CommandOutput from './components/CommandOutput';
import { executeCommands } from './services/api';

function App() {
  const [commands, setCommands] = useState('');
  const [output, setOutput] = useState([]);
  const [loading, setLoading] = useState(false);
  const fileInputRef = useRef(null);

  // Manejar cambios en el área de texto
  const handleCommandChange = (e) => {
    setCommands(e.target.value);
  };

  // Cargar archivo de script (.smia)
  const handleFileUpload = (e) => {
    const file = e.target.files[0];
    if (file) {
      const reader = new FileReader();
      reader.onload = (event) => {
        setCommands(event.target.result);
        addOutput(`✓ Archivo cargado: ${file.name}`, 'success');
      };
      reader.readAsText(file);
    }
  };

  // Agregar salida al área de output
  const addOutput = (message, type = 'info') => {
    const timestamp = new Date().toLocaleTimeString();
    setOutput(prev => [...prev, { message, type, timestamp }]);
  };

  // Ejecutar comandos
  const handleExecute = async () => {
    if (!commands.trim()) {
      addOutput('No hay comandos para ejecutar', 'warning');
      return;
    }

    setLoading(true);
    addOutput('━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━', 'separator');
    addOutput('Ejecutando comandos...', 'info');

    try {
      // Dividir por líneas y procesar cada comando
      const commandLines = commands.split('\n').filter(line => line.trim());
      
      for (const line of commandLines) {
        const trimmedLine = line.trim();
        
        // Ignorar líneas vacías
        if (!trimmedLine) continue;
        
        // Mostrar comentarios
        if (trimmedLine.startsWith('#')) {
          addOutput(trimmedLine, 'comment');
          continue;
        }

        // Ejecutar comando
        addOutput(`> ${trimmedLine}`, 'command');
        
        try {
          const response = await executeCommands(trimmedLine);
          
          // Mostrar output del backend C++
          if (response.output) {
            // Dividir el output en líneas y mostrar cada una
            const outputLines = response.output.split('\n').filter(l => l.trim());
            outputLines.forEach(line => {
              if (line.includes('[SUCCESS]')) {
                addOutput(line, 'success');
              } else if (line.includes('[ERROR]')) {
                addOutput(line, 'error');
              } else if (line.includes('[INFO]')) {
                addOutput(line, 'info');
              } else {
                addOutput(line, 'info');
              }
            });
          }
          
          // Mostrar errores si los hay
          if (response.error) {
            addOutput(`✗ ${response.error}`, 'error');
          }
          
          // Si no hay output ni error específicos
          if (!response.output && !response.error) {
            if (response.success) {
              addOutput('✓ Comando ejecutado correctamente', 'success');
            } else {
              addOutput('✗ Error al ejecutar comando', 'error');
            }
          }
        } catch (cmdError) {
          addOutput(`✗ Error: ${cmdError.message}`, 'error');
        }
      }
      
      addOutput('✓ Ejecución completada', 'success');
    } catch (error) {
      addOutput(`✗ Error general: ${error.message}`, 'error');
    } finally {
      setLoading(false);
      addOutput('━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━', 'separator');
    }
  };

  // Limpiar área de salida
  const handleClearOutput = () => {
    setOutput([]);
    addOutput('Salida limpiada', 'info');
  };

  // Limpiar área de entrada
  const handleClearInput = () => {
    setCommands('');
    addOutput('Entrada limpiada', 'info');
  };

  return (
    <div className="App">
      {/* Header */}
      <header className="app-header">
        <div className="header-content">
          <h1>🗂️ ExtreamFS</h1>
          <p>Sistema de Archivos EXT2 - Proyecto MIA 1S2026</p>
          <span className="carnet">Carnet: 202307534</span>
        </div>
      </header>

      {/* Main Content */}
      <div className="app-container">
        {/* Área de Entrada de Comandos */}
        <div className="panel input-panel">
          <div className="panel-header">
            <h2>Entrada de Comandos</h2>
            <div className="panel-actions">
              <button 
                className="btn btn-secondary"
                onClick={() => fileInputRef.current.click()}
                disabled={loading}
              >
                Cargar Script
              </button>
              <button 
                className="btn btn-secondary"
                onClick={handleClearInput}
                disabled={loading}
              >
                Limpiar
              </button>
              <input
                type="file"
                ref={fileInputRef}
                style={{ display: 'none' }}
                accept=".smia,.txt"
                onChange={handleFileUpload}
              />
            </div>
          </div>
          <CommandInput
            commands={commands}
            onChange={handleCommandChange}
            disabled={loading}
          />
          <div className="execute-section">
            <button
              className="btn btn-primary btn-execute"
              onClick={handleExecute}
              disabled={loading}
            >
              {loading ? 'Ejecutando...' : 'Ejecutar Comandos'}
            </button>
          </div>
        </div>

        {/* Área de Salida de Comandos */}
        <div className="panel output-panel">
          <div className="panel-header">
            <h2>Salida de Comandos</h2>
            <div className="panel-actions">
              <button 
                className="btn btn-secondary"
                onClick={handleClearOutput}
                disabled={loading}
              >
                Limpiar Salida
              </button>
            </div>
          </div>
          <CommandOutput output={output} />
        </div>
      </div>

      {/* Footer */}
      <footer className="app-footer">
        <p>Universidad de San Carlos de Guatemala - Facultad de Ingeniería</p>
        <p>Manejo e Implementación de Archivos - 2026</p>
      </footer>
    </div>
  );
}

export default App;
