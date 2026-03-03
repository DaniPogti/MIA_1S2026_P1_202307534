#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <fstream>

/**
 * @brief Clase FileManager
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
     * @param path Ruta del archivo
     * @return true si el archivo existe
     */
    static bool fileExists(const std::string& path);
    
    /**
     * @brief Verifica si un directorio existe
     * @param path Ruta del directorio
     * @return true si el directorio existe
     */
    static bool directoryExists(const std::string& path);
    
    /**
     * @brief Elimina un archivo
     * @param path Ruta del archivo
     * @return true si se eliminó exitosamente
     */
    static bool removeFile(const std::string& path);
    
    /**
     * @brief Obtiene el directorio padre de una ruta
     * @param path Ruta completa
     * @return Ruta del directorio padre
     */
    static std::string getParentDirectory(const std::string& path);
    
    /**
     * @brief Obtiene el nombre del archivo de una ruta
     * @param path Ruta completa
     * @return Nombre del archivo
     */
    static std::string getFileName(const std::string& path);
    
    /**
     * @brief Crea un archivo binario con ceros
     * @param path Ruta del archivo
     * @param size Tamaño en bytes
     * @return true si se creó exitosamente
     */
    static bool createBinaryFile(const std::string& path, int size);
    
    /**
     * @brief Lee datos de un archivo binario
     * @param path Ruta del archivo
     * @param offset Inicio de lectura en bytes
     * @param buffer Buffer donde se guardará la lectura
     * @param size Cantidad de bytes a leer
     * @return true si se leyó exitosamente
     */
    static bool readBinaryFile(const std::string& path, int offset, 
                               void* buffer, int size);
    
    /**
     * @brief Escribe datos en un archivo binario
     * @param path Ruta del archivo
     * @param offset Inicio de escritura en bytes
     * @param buffer Buffer con los datos a escribir
     * @param size Cantidad de bytes a escribir
     * @return true si se escribió exitosamente
     */
    static bool writeBinaryFile(const std::string& path, int offset, 
                                const void* buffer, int size);
    
    /**
     * @brief Obtiene el tamaño de un archivo
     * @param path Ruta del archivo
     * @return Tamaño en bytes, -1 si hay error
     */
    static long getFileSize(const std::string& path);
};

#endif // FILEMANAGER_H
