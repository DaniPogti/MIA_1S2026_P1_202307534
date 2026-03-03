#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <map>

/**
 * @brief Clase Parser
 * Parsea comandos y extrae parámetros
 */
class Parser {
public:
    /**
     * @brief Parsea una línea de comando
     * @param input Línea de comando completa
     * @return true si el parseo fue exitoso
     */
    static bool parse(const std::string& input);
    
    /**
     * @brief Obtiene el nombre del comando parseado
     * @return Nombre del comando en minúsculas
     */
    static std::string getCommand();
    
    /**
     * @brief Obtiene el valor de un parámetro
     * @param param Nombre del parámetro (sin guion)
     * @return Valor del parámetro, "" si no existe
     */
    static std::string getParameter(const std::string& param);
    
    /**
     * @brief Verifica si existe un parámetro
     * @param param Nombre del parámetro
     * @return true si el parámetro existe
     */
    static bool hasParameter(const std::string& param);
    
    /**
     * @brief Obtiene todos los parámetros parseados
     * @return Mapa de parámetros (nombre -> valor)
     */
    static std::map<std::string, std::string> getParameters();
    
    /**
     * @brief Convierte una cadena a minúsculas
     * @param str Cadena a convertir
     * @return Cadena en minúsculas
     */
    static std::string toLowerCase(const std::string& str);
    
    /**
     * @brief Limpia espacios en blanco al inicio y final
     * @param str Cadena a limpiar
     * @return Cadena sin espacios al inicio/final
     */
    static std::string trim(const std::string& str);

private:
    static std::string command;
    static std::map<std::string, std::string> parameters;
    
    /**
     * @brief Tokeniza la línea de comando respetando comillas
     * @param input Línea de comando
     * @return Vector de tokens
     */
    static std::vector<std::string> tokenize(const std::string& input);
};

#endif // PARSER_H
