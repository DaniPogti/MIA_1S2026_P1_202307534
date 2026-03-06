#ifndef COMMAND_H
#define COMMAND_H

#include <string>
#include <map>
#include <set>
#include "utils/Logger.h"

/**
 * @brief Clase abstracta base para todos los comandos
 * Todos los comandos del sistema heredarán de esta clase
 */
class Command {
public:
    /**
     * @brief Constructor por defecto
     */
    Command() {}
    
    /**
     * @brief Destructor virtual
     */
    virtual ~Command() {}
    
    /**
     * @brief Método abstracto para ejecutar el comando
     * Cada comando implementará su propia lógica
     */
    virtual void execute() = 0;
    
    /**
     * @brief Establece los parámetros del comando
     * @param params Mapa de parámetros (nombre -> valor)
     */
    virtual void setParameters(const std::map<std::string, std::string>& params) {
        this->parameters = params;
    }
    
    /**
     * @brief Obtiene el valor de un parámetro
     * @param key Nombre del parámetro
     * @return Valor del parámetro, "" si no existe
     */
    std::string getParameter(const std::string& key) const {
        auto it = parameters.find(key);
        if (it != parameters.end()) {
            return it->second;
        }
        return "";
    }
    
    /**
     * @brief Verifica si existe un parámetro
     * @param key Nombre del parámetro
     * @return true si el parámetro existe
     */
    bool hasParameter(const std::string& key) const {
        return parameters.find(key) != parameters.end();
    }
    
    /**
     * @brief Obtiene el nombre del comando
     * @return Nombre del comando en minúsculas
     */
    virtual std::string getName() const = 0;
    
protected:
    std::map<std::string, std::string> parameters;

    /**
     * @brief Verifica que no haya parámetros desconocidos
     * @param validKeys Conjunto de claves 
     * @return true si todos los parámetros validos
     */
    bool rejectUnknownParameters(const std::set<std::string>& validKeys) const {
        for (const auto& kv : parameters) {
            if (validKeys.find(kv.first) == validKeys.end()) {
                Logger::error("Parametro desconocido: -" + kv.first);
                return false;
            }
        }
        return true;
    }

    
    /**
     * @brief Valida los parámetros obligatorios
     * @param required Array de nombres de parámetros requeridos
     * @param count Cantidad de parámetros requeridos
     * @return true si todos los parámetros existen
     */
    bool validateRequiredParameters(const std::string* required, int count) const {
        for (int i = 0; i < count; i++) {
            if (!hasParameter(required[i])) {
                return false;
            }
        }
        return true;
    }
};

#endif // COMMAND_H
