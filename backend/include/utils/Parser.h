#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <map>

/**
 * @brief
 * Parsea comandos y extrae parámetros
 */
class Parser {
public:
    /**
     * @brief 
     * @param input 
     * @return 
     */
    static bool parse(const std::string& input);
    
    /**
     * @brief 
     * @return 
     */
    static std::string getCommand();
    
    /**
     * @brief
     * @param param 
     * @return 
     */
    static std::string getParameter(const std::string& param);
    
    /**
     * @brief 
     * @param param 
     * @return 
     */
    static bool hasParameter(const std::string& param);
    
    /**
     * @brief 
     * @return 
     */
    static std::map<std::string, std::string> getParameters();
    
    /**
     * @brief Convierte una cadena a minúsculas
     * @param str 
     * @return C
     */
    static std::string toLowerCase(const std::string& str);
    
    /**
     * @brief Limpia espacios en blanco al inicio y final
     * @param str 
     * @return 
     */
    static std::string trim(const std::string& str);

private:
    static std::string command;
    static std::map<std::string, std::string> parameters;
    
    /**
     * @brief Tokeniza la línea de comando respetando comillas
     * @param input 
     * @return 
     */
    static std::vector<std::string> tokenize(const std::string& input);
};

#endif // PARSER_H
