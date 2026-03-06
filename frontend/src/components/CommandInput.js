import React from 'react';
import './CommandInput.css';

function CommandInput({ commands, onChange, disabled }) {
  return (
    <div className="command-input-container">
      <textarea
        className="command-textarea"
        value={commands}
        onChange={onChange}
        disabled={disabled}
        placeholder="Escribir Comandos aqui :P"
        spellCheck="false"
      />
      <div className="command-input-footer">
        <span className="line-count">
          {commands.split('\n').length} línea{commands.split('\n').length !== 1 ? 's' : ''}
        </span>
        <span className="char-count">
          {commands.length} caractere{commands.length !== 1 ? 's' : ''}
        </span>
      </div>
    </div>
  );
}

export default CommandInput;
