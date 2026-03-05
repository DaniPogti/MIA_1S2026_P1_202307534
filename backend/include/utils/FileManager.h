#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <fstream>

/**
 * @brief 
 * Manejo de archivos y directorios
 */
class FileManager {
public:
    /**
     * @brief Crea un directorio y todos sus padres si no existen
     * @param path Ruta del directorio
     * @return true si se creó exitosamente o ya existe
     */
    static bool createDirectory(const std::string& path);
    
    /**
     * @brief Verifica si un archivo existe
     * @param path 
     * @return 
     */
    static bool fileExists(const std::string& path);
    
    /**
     * @brief 
     * @param path 
     * @return 
     */
    static bool directoryExists(const std::string& path);
    
    /**
     * @brief Elimina un archivo
     * @param path 
     * @return 
     */
    static bool removeFile(const std::string& path);
    
    /**
     * @brief Obtiene el directorio padre 
     * @param path 
     * @return 
     */
    static std::string getParentDirectory(const std::string& path);
    
    /**
     * @brief Obtiene el nombre del archivo 
     * @param path 
     * @return 
     */
    static std::string getFileName(const std::string& path);
    
    /**
     * @brief Crea un archivo binario c
     * @param path 
     * @param size 
     * @return 
     */
    static bool createBinaryFile(const std::string& path, int size);
    
    /**
     * @brief Lee datos archivo binario
     * @param path 
     * @param offset lectura en bytes
     * @param buffer Buffer donde se guardará la lectura
     * @param size Cantidad de bytes a leer
     * @return 
     */
    static bool readBinaryFile(const std::string& path, int offset, 
                               void* buffer, int size);
    
    /**
     * @brief Escribe datos en un archivo binario
     * @param path 
     * @param offset 
     * @param buffer 
     * @param size 
     * @return 
     */
    static bool writeBinaryFile(const std::string& path, int offset, 
                                const void* buffer, int size);
    
    /**
     * @brief Obtiene el tamaño de un archivo
     * @param path 
     * @return Tamaño en bytes -1 si hay error
     */
    static long getFileSize(const std::string& path);
};

#endif // FILEMANAGER_H
