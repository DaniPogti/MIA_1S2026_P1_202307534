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
        placeholder="Escribe tus comandos aquí o carga un archivo de script .smia&#10;&#10;Ejemplos:&#10;mkdisk -size=3000 -unit=K -path=/home/Disco1.mia&#10;fdisk -size=300 -path=/home/Disco1.mia -name=Particion1&#10;mount -path=/home/Disco1.mia -name=Particion1&#10;&#10;# Los comentarios comienzan con #"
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
