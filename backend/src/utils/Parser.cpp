#include "utils/Parser.h"
#include <algorithm>
#include <sstream>
#include <cctype>

// Inicialización de variables estáticas
std::string Parser::command = "";
std::map<std::string, std::string> Parser::parameters;

/**
 * @brief Parsea una línea de comando
 */
bool Parser::parse(const std::string& input) {
    // Limpiar datos anteriores
    command = "";
    parameters.clear();
    
    // Limpiar espacios y verificar que no esté vacío
    std::string cleanInput = trim(input);
    if (cleanInput.empty() || cleanInput[0] == '#') {
        return false; // Línea vacía o comentario
    }
    
    // Tokenizar la entrada
    std::vector<std::string> tokens = tokenize(cleanInput);
    if (tokens.empty()) {
        return false;
    }
    
    // El primer token es el comando
    command = toLowerCase(tokens[0]);
    
    // Procesar parámetros (formato: -param=valor)
    for (size_t i = 1; i < tokens.size(); i++) {
        std::string token = tokens[i];
        
        // Verificar que sea un parámetro (empieza con -)
        if (token[0] != '-') {
            continue;
        }
        
        // Buscar el signo =
        size_t equalPos = token.find('=');
        if (equalPos == std::string::npos) {
            // Parámetro sin valor (ej: -r, -p)
            std::string paramName = toLowerCase(token.substr(1));
            parameters[paramName] = "";
        } else {
            // Parámetro con valor (ej: -size=100)
            std::string paramName = toLowerCase(token.substr(1, equalPos - 1));
            std::string paramValue = token.substr(equalPos + 1);
            
            // Remover comillas si existen
            if (paramValue.length() >= 2 && 
                paramValue.front() == '"' && paramValue.back() == '"') {
                paramValue = paramValue.substr(1, paramValue.length() - 2);
            }
            
            parameters[paramName] = paramValue;
        }
    }
    
    return true;
}

/**
 * @brief Obtiene el comando parseado
 */
std::string Parser::getCommand() {
    return command;
}

/**
 * @brief Obtiene el valor de un parámetro
 */
std::string Parser::getParameter(const std::string& param) {
    std::string lowerParam = toLowerCase(param);
    if (parameters.find(lowerParam) != parameters.end()) {
        return parameters[lowerParam];
    }
    return "";
}

/**
 * @brief Verifica si existe un parámetro
 */
bool Parser::hasParameter(const std::string& param) {
    std::string lowerParam = toLowerCase(param);
    return parameters.find(lowerParam) != parameters.end();
}

/**
 * @brief Obtiene todos los parámetros
 */
std::map<std::string, std::string> Parser::getParameters() {
    return parameters;
}

/**
 * @brief Convierte a minúsculas
 */
std::string Parser::toLowerCase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}

/**
 * @brief Limpia espacios en blanco
 */
std::string Parser::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) {
        return "";
    }
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, last - first + 1);
}

/**
 * @brief Tokeniza respetando comillas
 */
std::vector<std::string> Parser::tokenize(const std::string& input) {
    std::vector<std::string> tokens;
    std::string current = "";
    bool inQuotes = false;
    
    for (size_t i = 0; i < input.length(); i++) {
        char c = input[i];
        
        if (c == '"') {
            inQuotes = !inQuotes;
            current += c;
        } else if (std::isspace(c) && !inQuotes) {
            if (!current.empty()) {
                tokens.push_back(current);
                current = "";
            }
        } else {
            current += c;
        }
    }
    
    // Agregar el último token
    if (!current.empty()) {
        tokens.push_back(current);
    }
    
    return tokens;
}
