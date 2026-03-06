#include "commands/MkdiskCommand.h"
#include "structures/MBR.h"
#include "utils/Logger.h"
#include "utils/FileManager.h"
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <sys/stat.h>
#include <algorithm>
#include <iostream>

MkdiskCommand::MkdiskCommand() {}

MkdiskCommand::~MkdiskCommand() {}

std::string MkdiskCommand::getName() const {
    return "mkdisk";
}

void MkdiskCommand::execute() {
    Logger::info("=== Ejecutando comando MKDISK ===");
    
    // Validar parámetros
    if (!validateParameters()) {
        return;
    }
    
    // Obtener parámetros
    std::string path = getParameter("path");
    long long sizeInBytes = getSizeInBytes();
    
    if (sizeInBytes <= 0) {
        Logger::error("El tamaño del disco debe ser mayor a 0");
        return;
    }
    
    // Obtener fit (opcional, default 'F')
    std::string fitParam = getParameter("fit");
    char fit = 'F'; // First Fit por defecto
    
    if (!fitParam.empty()) {
        std::string fitUpper = fitParam;
        std::transform(fitUpper.begin(), fitUpper.end(), fitUpper.begin(), ::toupper);
        
        if (fitUpper == "BF") {
            fit = 'B';
        } else if (fitUpper == "FF") {
            fit = 'F';
        } else if (fitUpper == "WF") {
            fit = 'W';
        } else {
            Logger::error("Valor de fit inválido. Use BF, FF o WF");
            return;
        }
    }
    
    Logger::info("Parámetros:");
    Logger::info("  - Tamaño: " + std::to_string(sizeInBytes) + " bytes");
    Logger::info("  - Ruta: " + path);
    Logger::info("  - Ajuste: " + std::string(1, fit) + "F");
    
    // Crear directorios si no existen
    if (!createDirectories(path)) {
        Logger::error("No se pudieron crear los directorios para la ruta: " + path);
        return;
    }
    
    // Verificar si el archivo ya existe
    std::ifstream checkFile(path);
    if (checkFile.good()) {
        checkFile.close();
        Logger::warning("El archivo ya existe: " + path);
        Logger::warning("Sobrescribiendo archivo existente...");
    }
    
    // Crear archivo del disco
    if (!createDiskFile(path, sizeInBytes)) {
        Logger::error("No se pudo crear el archivo del disco");
        return;
    }
    
    // Escribir MBR
    if (!writeMBR(path, sizeInBytes, fit)) {
        Logger::error("No se pudo escribir el MBR del disco");
        return;
    }
    
    Logger::success("Disco creado exitosamente: " + path);
    Logger::success("  Tamaño: " + std::to_string(sizeInBytes) + " bytes");
}

bool MkdiskCommand::validateParameters() {
    // Rechazar parámetros desconocidos
    if (!rejectUnknownParameters({"size", "unit", "fit", "path"})) {
        return false;
    }

    // Validar parámetro obligatorio: size
    if (!hasParameter("size")) {
        Logger::error("Falta el parámetro obligatorio: -size");
        return false;
    }
    
    std::string sizeStr = getParameter("size");
    try {
        int size = std::stoi(sizeStr);
        if (size <= 0) {
            Logger::error("El tamaño debe ser un número positivo mayor a 0");
            return false;
        }
    } catch (const std::exception& e) {
        Logger::error("El valor de size no es un número válido: " + sizeStr);
        return false;
    }
    
    // Validar parámetro obligatorio: path
    if (!hasParameter("path")) {
        Logger::error("Falta el parámetro obligatorio: -path");
        return false;
    }
    
    std::string path = getParameter("path");
    if (path.empty()) {
        Logger::error("La ruta no puede estar vacía");
        return false;
    }
    
    // Validar extensión .mia
    if (path.length() < 4 || path.substr(path.length() - 4) != ".mia") {
        Logger::error("El archivo debe tener extensión .mia");
        return false;
    }
    
    // Validar unit (opcional)
    if (hasParameter("unit")) {
        std::string unit = getParameter("unit");
        std::string unitUpper = unit;
        std::transform(unitUpper.begin(), unitUpper.end(), unitUpper.begin(), ::toupper);
        
        if (unitUpper != "K" && unitUpper != "M") {
            Logger::error("Unidad inválida: " + unit + ". Use K o M");
            return false;
        }
    }
    
    return true;
}

long long MkdiskCommand::getSizeInBytes() {
    std::string sizeStr = getParameter("size");
    int size = std::stoi(sizeStr);
    
    // Obtener unidad (opcional, default 'M')
    std::string unit = getParameter("unit");
    if (unit.empty()) {
        unit = "M";
    }
    
    std::transform(unit.begin(), unit.end(), unit.begin(), ::toupper);
    
    long long sizeInBytes = 0;
    
    if (unit == "K") {
        sizeInBytes = static_cast<long long>(size) * 1024;
    } else if (unit == "M") {
        sizeInBytes = static_cast<long long>(size) * 1024 * 1024;
    }
    
    return sizeInBytes;
}

bool MkdiskCommand::createDirectories(const std::string& path) {
    // Encontrar la última barra para separar el directorio del nombre del archivo
    size_t lastSlash = path.find_last_of("/\\");
    
    if (lastSlash == std::string::npos) {
        // No hay directorio, se crea en el directorio actual
        return true;
    }
    
    std::string directory = path.substr(0, lastSlash);
    
    // Crear directorios recursivamente
    std::string currentPath = "";
    size_t pos = 0;
    
    // Saltar la primera barra si es ruta absoluta
    if (directory[0] == '/') {
        currentPath = "/";
        pos = 1;
    }
    
    while (pos < directory.length()) {
        size_t nextSlash = directory.find_first_of("/\\", pos);
        
        if (nextSlash == std::string::npos) {
            nextSlash = directory.length();
        }
        
        std::string dirName = directory.substr(pos, nextSlash - pos);
        
        if (!dirName.empty()) {
            currentPath += dirName;
            
            // Intentar crear el directorio
            struct stat st;
            if (stat(currentPath.c_str(), &st) != 0) {
                // El directorio no existe, crearlo
                if (mkdir(currentPath.c_str(), 0777) != 0) {
                    Logger::error("No se pudo crear el directorio: " + currentPath);
                    return false;
                }
                Logger::info("Directorio creado: " + currentPath);
            }
            
            currentPath += "/";
        }
        
        pos = nextSlash + 1;
    }
    
    return true;
}

bool MkdiskCommand::createDiskFile(const std::string& path, long long sizeInBytes) {
    Logger::info("Creando archivo de disco: " + path);
    
    std::ofstream diskFile(path, std::ios::binary | std::ios::out);
    
    if (!diskFile) {
        Logger::error("No se pudo abrir el archivo para escritura: " + path);
        return false;
    }
    
    // Buffer de 1024 bytes inicializado con 0s
    char buffer[1024];
    std::memset(buffer, 0, 1024);
    
    long long bytesWritten = 0;
    long long remainingBytes = sizeInBytes;
    
    // Escribir el archivo en bloques de 1024 bytes
    while (remainingBytes > 0) {
        long long bytesToWrite = (remainingBytes >= 1024) ? 1024 : remainingBytes;
        
        diskFile.write(buffer, bytesToWrite);
        
        if (!diskFile) {
            Logger::error("Error al escribir en el archivo");
            diskFile.close();
            return false;
        }
        
        bytesWritten += bytesToWrite;
        remainingBytes -= bytesToWrite;
        
        // Mostrar progreso cada 10%
        if (sizeInBytes >= 1024 * 1024) { // Solo para archivos >= 1MB
            long long progress = (bytesWritten * 100) / sizeInBytes;
            static long long lastProgress = -1;
            if (progress != lastProgress && progress % 10 == 0) {
                Logger::info("  Progreso: " + std::to_string(progress) + "%");
                lastProgress = progress;
            }
        }
    }
    
    diskFile.close();
    Logger::success("Archivo creado: " + std::to_string(bytesWritten) + " bytes escritos");
    
    return true;
}

bool MkdiskCommand::writeMBR(const std::string& path, long long sizeInBytes, char fit) {
    Logger::info("Escribiendo MBR...");
    
    // Crear estructura MBR
    MBR mbr;
    
    // Inicializar valores
    mbr.mbr_tamano = static_cast<int>(sizeInBytes);
    mbr.mbr_fecha_creacion = std::time(nullptr);
    
    // Generar signature aleatorio
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    mbr.mbr_dsk_signature = std::rand();
    
    mbr.dsk_fit = fit;
    
    // Las 4 particiones ya están inicializadas por el constructor de MBR
    // (el constructor de Partition las inicializa vacías)
    
    // Abrir archivo para escritura en el inicio
    std::fstream diskFile(path, std::ios::binary | std::ios::in | std::ios::out);
    
    if (!diskFile) {
        Logger::error("No se pudo abrir el archivo para escribir el MBR");
        return false;
    }
    
    // Posicionarse al inicio del archivo
    diskFile.seekp(0, std::ios::beg);
    
    // Escribir MBR
    diskFile.write(reinterpret_cast<char*>(&mbr), sizeof(MBR));
    
    if (!diskFile) {
        Logger::error("Error al escribir el MBR");
        diskFile.close();
        return false;
    }
    
    diskFile.close();
    
    Logger::success("MBR escrito exitosamente");
    Logger::info("  - Tamaño disco: " + std::to_string(mbr.mbr_tamano) + " bytes");
    Logger::info("  - Signature: " + std::to_string(mbr.mbr_dsk_signature));
    Logger::info("  - Ajuste: " + std::string(1, mbr.dsk_fit) + "F");
    
    return true;
}
