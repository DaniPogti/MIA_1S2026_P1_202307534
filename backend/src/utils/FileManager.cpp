#include "utils/FileManager.h"
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <iostream>

/**
 * @brief Crea un directorio y sus padres
 */
bool FileManager::createDirectory(const std::string& path) {
    if (path.empty()) {
        return false;
    }
    
    // Si ya existe, retornar true
    if (directoryExists(path)) {
        return true;
    }
    
    // Obtener el directorio padre
    std::string parent = getParentDirectory(path);
    
    // Crear el directorio padre recursivamente
    if (!parent.empty() && parent != path) {
        if (!createDirectory(parent)) {
            return false;
        }
    }
    
    // Crear el directorio actual
    int result = mkdir(path.c_str(), 0755);
    return result == 0 || directoryExists(path);
}

/**
 * @brief Verifica si un archivo existe
 */
bool FileManager::fileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0 && S_ISREG(buffer.st_mode));
}

/**
 * @brief Verifica si un directorio existe
 */
bool FileManager::directoryExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0 && S_ISDIR(buffer.st_mode));
}

/**
 * @brief Elimina un archivo
 */
bool FileManager::removeFile(const std::string& path) {
    return unlink(path.c_str()) == 0;
}

/**
 * @brief Obtiene el directorio padre
 */
std::string FileManager::getParentDirectory(const std::string& path) {
    size_t pos = path.find_last_of("/\\");
    if (pos == std::string::npos) {
        return "";
    }
    return path.substr(0, pos);
}

/**
 * @brief Obtiene el nombre del archivo
 */
std::string FileManager::getFileName(const std::string& path) {
    size_t pos = path.find_last_of("/\\");
    if (pos == std::string::npos) {
        return path;
    }
    return path.substr(pos + 1);
}

/**
 * @brief Crea un archivo binario lleno de ceros
 */
bool FileManager::createBinaryFile(const std::string& path, int size) {
    if (size <= 0) {
        return false;
    }
    
    // Crear directorio padre si no existe
    std::string parent = getParentDirectory(path);
    if (!parent.empty() && !createDirectory(parent)) {
        return false;
    }
    
    // Abrir archivo en modo binario
    std::ofstream file(path, std::ios::binary | std::ios::out);
    if (!file.is_open()) {
        return false;
    }
    
    // Usar buffer de 1KB para escribir más rápido
    const int BUFFER_SIZE = 1024;
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, BUFFER_SIZE);
    
    int remaining = size;
    while (remaining > 0) {
        int writeSize = (remaining < BUFFER_SIZE) ? remaining : BUFFER_SIZE;
        file.write(buffer, writeSize);
        if (!file.good()) {
            file.close();
            return false;
        }
        remaining -= writeSize;
    }
    
    file.close();
    return true;
}

/**
 * @brief Lee datos de un archivo binario
 */
bool FileManager::readBinaryFile(const std::string& path, int offset, 
                                 void* buffer, int size) {
    if (!fileExists(path) || size <= 0) {
        return false;
    }
    
    std::ifstream file(path, std::ios::binary | std::ios::in);
    if (!file.is_open()) {
        return false;
    }
    
    // Mover el cursor a la posición indicada
    file.seekg(offset, std::ios::beg);
    if (!file.good()) {
        file.close();
        return false;
    }
    
    // Leer los datos
    file.read(static_cast<char*>(buffer), size);
    bool success = file.good() || file.eof();
    
    file.close();
    return success;
}

/**
 * @brief Escribe datos en un archivo binario
 */
bool FileManager::writeBinaryFile(const std::string& path, int offset, 
                                  const void* buffer, int size) {
    if (!fileExists(path) || size <= 0) {
        return false;
    }
    
    std::fstream file(path, std::ios::binary | std::ios::in | std::ios::out);
    if (!file.is_open()) {
        return false;
    }
    
    // Mover el cursor a la posición indicada
    file.seekp(offset, std::ios::beg);
    if (!file.good()) {
        file.close();
        return false;
    }
    
    // Escribir los datos
    file.write(static_cast<const char*>(buffer), size);
    bool success = file.good();
    
    file.close();
    return success;
}

/**
 * @brief Obtiene el tamaño de un archivo
 */
long FileManager::getFileSize(const std::string& path) {
    struct stat buffer;
    if (stat(path.c_str(), &buffer) != 0) {
        return -1;
    }
    return buffer.st_size;
}
