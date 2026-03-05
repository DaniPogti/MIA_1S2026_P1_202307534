#ifndef COMMAND_H
#define COMMAND_H

#include <string>
#include <map>

/**
 * @brief Clase abstracta base de los comandos
 * comandos heredarán esta clase
 */
class Command {
public:
    /**
     * @brief Constructor 
     */
    Command() {}
    
    /**
     * @brief Destructor 
     */
    virtual ~Command() {}
    
    /**
     * @brief bstracto para ejecutar comando
     * 
     */
    virtual void execute() = 0;
    
    /**
     * @brief parámetros comando
     * @param params Mapa de parámetros nombre y valor
     */
    virtual void setParameters(const std::map<std::string, std::string>& params) {
        this->parameters = params;
    }
    
    /**
     * @brief Obtiene el valor parámetro
     * @param key Nombre 
     * @return Valor parámetro "" si no existe
     */
    std::string getParameter(const std::string& key) const {
        auto it = parameters.find(key);
        if (it != parameters.end()) {
            return it->second;
        }
        return "";
    }
    
    /**
     * @brief si existe un parámetro
     * @param key Nombre d
     * @return true si existe
     */
    bool hasParameter(const std::string& key) const {
        return parameters.find(key) != parameters.end();
    }
    
    /**
     * @brief Obtiene nombre comando
     * @return Nombre comando minúsculas
     */
    virtual std::string getName() const = 0;
    
protected:
    std::map<std::string, std::string> parameters; 
    
    /**
     * @brief Valida los parámetros obligatorios
     * @param required Array de nombres parámetros 
     * @param count Cantidad de parámetros 
     * @return true si parámetros existen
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
