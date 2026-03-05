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
     * @brief mensaje de advertencia
     * @param message 
     */
    static void warning(const std::string& message);
    
    /**
     * @brief mensaje de error
     * @param message 
     */
    static void error(const std::string& message);
    
    /**
     * @brief 
     * @param message 
     */
    static void debug(const std::string& message);
    
    /**
     * @brief 
     * @param type 
     * @param message 
     */
    static void log(MessageType type, const std::string& message);
    
    /**
     * @brief H
     * @param enabled 
     */
    static void setDebugMode(bool enabled);
    
    /**
     * @brief 
     * @return 
     */
    static bool isDebugMode();
    
    /**
     * @brief 
     * @return 
     */
    static std::string getOutput();
    
    /**
     * @brief 
     */
    static void clear();

private:
    static bool debugMode;
    static std::stringstream outputBuffer;
    
    /**
     * @brief 
     * @param type 
     * @return 
     */
    static std::string getPrefix(MessageType type);
};

#endif // LOGGER_H
