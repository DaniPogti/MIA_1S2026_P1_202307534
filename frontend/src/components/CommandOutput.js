import React, { useEffect, useRef } from 'react';
import './CommandOutput.css';

function CommandOutput({ output }) {
  const outputEndRef = useRef(null);

  // Auto-scroll al final cuando hay nueva salida
  useEffect(() => {
    outputEndRef.current?.scrollIntoView({ behavior: 'smooth' });
  }, [output]);

  const getOutputClass = (type) => {
    return `output-line output-${type}`;
  };

  const formatMessage = (message, type) => {
    if (type === 'data') {
      return <pre className="output-data">{message}</pre>;
    }
    return message;
  };

  return (
    <div className="command-output-container">
      <div className="output-content">
        {output.length === 0 ? (
          <div className="output-empty">
            <div className="empty-icon">📋</div>
            <p>No hay salida aún</p>
            <p className="empty-hint">Los resultados de los comandos aparecerán aquí</p>
          </div>
        ) : (
          output.map((item, index) => (
            <div key={index} className={getOutputClass(item.type)}>
              {item.type !== 'separator' && item.type !== 'data' && (
                <span className="output-timestamp">[{item.timestamp}]</span>
              )}
              <span className="output-message">
                {formatMessage(item.message, item.type)}
              </span>
            </div>
          ))
        )}
        <div ref={outputEndRef} />
      </div>
    </div>
  );
}

export default CommandOutput;
