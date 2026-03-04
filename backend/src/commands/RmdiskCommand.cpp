#include "commands/RmdiskCommand.h"
#include "utils/Logger.h"
#include <fstream>
#include <sys/stat.h>
#include <unistd.h>
#include <iostream>

RmdiskCommand::RmdiskCommand() {}

RmdiskCommand::~RmdiskCommand() {}

std::string RmdiskCommand::getName() const {
    return "rmdisk";
}

void RmdiskCommand::execute() {
    Logger::info("=== Ejecutando comando RMDISK ===");
    
    // Validar parámetros
    if (!validateParameters()) {
        return;
    }
    
    // Obtener parámetro path
    std::string path = getParameter("path");
    
    Logger::info("Parámetros:");
    Logger::info("  - Ruta: " + path);
    
    // Verificar si el archivo existe
    if (!fileExists(path)) {
        Logger::error("El archivo no existe: " + path);
        Logger::error("No se puede eliminar un archivo que no existe");
        return;
    }
    
    // Solicitar confirmación (para evitar eliminaciones accidentales)
    if (!confirmDeletion(path)) {
        Logger::warning("Eliminación cancelada por el usuario");
        return;
    }
    
    // Intentar eliminar el archivo
    if (remove(path.c_str()) == 0) {
        Logger::success("Disco eliminado exitosamente: " + path);
    } else {
        Logger::error("No se pudo eliminar el archivo: " + path);
        Logger::error("Verifica los permisos del archivo");
    }
}

bool RmdiskCommand::validateParameters() {
    // Validar parámetro obligatorio: path
    if (!hasParameter("path")) {
        Logger::error("Falta el parámetro obligatorio: -path");
        Logger::error("Uso: rmdisk -path=/ruta/al/disco.mia");
        return false;
    }
    
    std::string path = getParameter("path");
    
    // Verificar que la ruta no esté vacía
    if (path.empty()) {
        Logger::error("La ruta del disco no puede estar vacía");
        return false;
    }
    
    // Verificar que la ruta termine en .mia
    if (path.length() < 4 || path.substr(path.length() - 4) != ".mia") {
        Logger::warning("La ruta no termina en .mia: " + path);
        Logger::warning("Se recomienda usar archivos .mia para discos virtuales");
    }
    
    return true;
}

bool RmdiskCommand::fileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

bool RmdiskCommand::confirmDeletion(const std::string& path) {
    // Para el proyecto, asumimos confirmación automática
    // En una aplicación real, esto pediría confirmación al usuario
    
    Logger::warning("¿Está seguro que desea eliminar el disco: " + path + "?");
    Logger::warning("Esta operación no se puede deshacer");
    Logger::info("Procediendo con la eliminación...");
    
    // En modo interactivo, aquí iría la confirmación del usuario:
    // std::string response;
    // std::cout << "Escriba 'si' para confirmar: ";
    // std::getline(std::cin, response);
    // return (response == "si" || response == "SI" || response == "s" || response == "S");
    
    // Por ahora, siempre confirmamos para que funcione con el frontend
    return true;
}
