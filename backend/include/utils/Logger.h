#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <sstream>

/**
 * @brief Clase Logger
 * Sistema de logging y mensajes
 */
class Logger {
public:
    /**
     * @brief Tipos de mensaje
     */
    enum MessageType {
        INFO,       // Información general
        SUCCESS,    // Operación exitosa
        WARNING,    // Advertencia
        ERROR_MSG,  // Error
        DEBUG       // Debug (solo en modo debug)
    };
    
    /**
     * @brief Registra un mensaje de información
     * @param message Mensaje a mostrar
     */
    static void info(const std::string& message);
    
    /**
     * @brief Registra un mensaje de éxito
     * @param message Mensaje a mostrar
     */
    static void success(const std::string& message);
    
    /**
     * @brief Registra un mensaje de advertencia
     * @param message Mensaje a mostrar
     */
    static void warning(const std::string& message);
    
    /**
     * @brief Registra un mensaje de error
     * @param message Mensaje a mostrar
     */
    static void error(const std::string& message);
    
    /**
     * @brief Registra un mensaje de debug
     * @param message Mensaje a mostrar
     */
    static void debug(const std::string& message);
    
    /**
     * @brief Registra un mensaje genérico
     * @param type Tipo de mensaje
     * @param message Mensaje a mostrar
     */
    static void log(MessageType type, const std::string& message);
    
    /**
     * @brief Habilita o deshabilita el modo debug
     * @param enabled true para habilitar debug
     */
    static void setDebugMode(bool enabled);
    
    /**
     * @brief Verifica si el modo debug está habilitado
     * @return true si el modo debug está activo
     */
    static bool isDebugMode();
    
    /**
     * @brief Obtiene todos los mensajes registrados
     * @return String con todos los mensajes
     */
    static std::string getOutput();
    
    /**
     * @brief Limpia el buffer de salida
     */
    static void clear();

private:
    static bool debugMode;
    static std::stringstream outputBuffer;
    
    /**
     * @brief Obtiene el prefijo del tipo de mensaje
     * @param type Tipo de mensaje
     * @return Prefijo formateado
     */
    static std::string getPrefix(MessageType type);
};

#endif // LOGGER_H
