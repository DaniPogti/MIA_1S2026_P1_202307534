#include "utils/Logger.h"
#include <iostream>

// Inicialización de variables estáticas
bool Logger::debugMode = false;
std::stringstream Logger::outputBuffer;

/**
 * @brief Mensaje de información
 */
void Logger::info(const std::string& message) {
    log(INFO, message);
}

/**
 * @brief Mensaje de éxito
 */
void Logger::success(const std::string& message) {
    log(SUCCESS, message);
}

/**
 * @brief Mensaje de advertencia
 */
void Logger::warning(const std::string& message) {
    log(WARNING, message);
}

/**
 * @brief Mensaje de error
 */
void Logger::error(const std::string& message) {
    log(ERROR_MSG, message);
}

/**
 * @brief Mensaje de debug
 */
void Logger::debug(const std::string& message) {
    if (debugMode) {
        log(DEBUG, message);
    }
}

/**
 * @brief Registra un mensaje
 */
void Logger::log(MessageType type, const std::string& message) {
    std::string fullMessage = getPrefix(type) + message;
    
    // Mostrar en consola
    std::cout << fullMessage << std::endl;
    
    // Guardar en buffer para la salida del frontend
    outputBuffer << fullMessage << std::endl;
}

/**
 * @brief Habilita/deshabilita modo debug
 */
void Logger::setDebugMode(bool enabled) {
    debugMode = enabled;
}

/**
 * @brief Verifica si está en modo debug
 */
bool Logger::isDebugMode() {
    return debugMode;
}

/**
 * @brief Obtiene toda la salida acumulada
 */
std::string Logger::getOutput() {
    return outputBuffer.str();
}

/**
 * @brief Limpia el buffer de salida
 */
void Logger::clear() {
    outputBuffer.str("");
    outputBuffer.clear();
}

/**
 * @brief Obtiene el prefijo según el tipo de mensaje
 */
std::string Logger::getPrefix(MessageType type) {
    switch (type) {
        case INFO:
            return "[INFO] ";
        case SUCCESS:
            return "[SUCCESS] ";
        case WARNING:
            return "[WARNING] ";
        case ERROR_MSG:
            return "[ERROR] ";
        case DEBUG:
            return "[DEBUG] ";
        default:
            return "";
    }
}
