import axios from 'axios';

// URL base del backend (el proxy redirige /api a http://localhost:5000/api)
const API_BASE_URL = '/api';

/**
 * Ejecuta una lista de comandos en UN SOLO proceso extreamfs.
 * @param {string[]} commandList - Array de comandos a ejecutar
 * @returns {Promise} - Promesa con la respuesta del servidor
 */
export const executeCommands = async (commandList) => {
  try {
    const response = await axios.post(`${API_BASE_URL}/execute`, {
      commands: commandList
    });
    return response.data;
  } catch (error) {
    console.error('Error al ejecutar comandos:', error);
    return {
      success: false,
      output: '',
      error: error.response?.data?.message || error.message || 'Error de conexión con el servidor'
    };
  }
};

/**
 * Ejecuta comandos desde un archivo (mismo mecanismo: un solo proceso)
 * @param {string} content - Contenido del archivo con comandos
 * @returns {Promise} - Promesa con la respuesta del servidor
 */
export const executeCommandsFromFile = async (content) => {
  try {
    const response = await axios.post(`${API_BASE_URL}/execute-file`, { content });
    return response.data;
  } catch (error) {
    console.error('Error al ejecutar archivo de comandos:', error);
    return {
      success: false,
      output: '',
      error: error.response?.data?.message || error.message || 'Error de conexión con el servidor'
    };
  }
};

/**
 * Verifica el estado del servidor
 * @returns {Promise} - Promesa con el estado del servidor
 */
export const checkServerStatus = async () => {
  try {
    const response = await axios.get(`${API_BASE_URL}/health`);
    return response.data;
  } catch (error) {
    console.error('Error al verificar estado del servidor:', error);
    return {
      status: 'error',
      message: 'Servidor no disponible'
    };
  }
};

export default { executeCommands, executeCommandsFromFile, checkServerStatus };
