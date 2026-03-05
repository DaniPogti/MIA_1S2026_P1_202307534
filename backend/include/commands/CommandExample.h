/**
 * @file CommandExample.h
 * @brief Ejemplo de cómo implementar un comando heredando de Command
 * 
 * Este archivo es un ejemplo/plantilla. NO se compilará.
 * Muestra cómo se implementarán los comandos reales en DÍA 2-3.
 * 
 * Para implementar un comando real:
 * 1. Crear Mkdisk.h similar a este ejemplo
 * 2. Implementar execute() con la lógica real
 * 3. Compilarlo y agregarlo al proyecto
 */

/*

#ifndef MKDISK_H
#define MKDISK_H

#include "Command.h"
#include "utils/Logger.h"
#include "utils/FileManager.h"

class Mkdisk : public Command {
public:
    Mkdisk() {}
    ~Mkdisk() {}
    
    std::string getName() const override {
        return "mkdisk";
    }
    
    void execute() override {
        // 1. Validar parámetros obligatorios
        const std::string required[] = {"size", "path"};
        if (!validateRequiredParameters(required, 2)) {
            Logger::error("Faltan parámetros obligatorios: -size y -path");
            return;
        }
        
        // 2. Obtener parámetros
        std::string sizeStr = getParameter("size");
        std::string path = getParameter("path");
        std::string unit = getParameter("unit");  // Opcional
        std::string fit = getParameter("fit");    // Opcional
        
        // 3. Implementar lógica del comando
        Logger::info("Creando disco: " + path);
        // ... Lógica para crear disco ...
        Logger::success("Disco creado exitosamente");
    }
};

#endif // MKDISK_H ESTE ARCHIVO LO VOY A BORRAR DESPUES 

*/
