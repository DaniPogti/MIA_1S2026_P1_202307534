#include "commands/Command.h"
#include "utils/Logger.h"
#include <iostream>

/**
 * @brief Comando de prueba para validar que Command funciona
 * Este archivo NO se compilará en el proyecto final
 * Es solo para demostración
 */
class TestCommand : public Command {
public:
    std::string getName() const override {
        return "test";
    }
    
    void execute() override {
        Logger::info("Ejecutando comando de prueba");
        
        // Verificar parámetros
        if (hasParameter("name")) {
            Logger::success("Parámetro 'name': " + getParameter("name"));
        } else {
            Logger::warning("No se proporcionó parámetro 'name'");
        }
    }
};

// Función main de prueba (NO compilar en el proyecto)
/*
int main() {
    TestCommand cmd;
    
    std::map<std::string, std::string> params;
    params["name"] = "prueba";
    params["value"] = "123";
    
    cmd.setParameters(params);
    cmd.execute();
    
    return 0;
}
*/
