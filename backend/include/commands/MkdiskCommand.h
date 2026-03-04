#ifndef MKDISKCOMMAND_H
#define MKDISKCOMMAND_H

#include "Command.h"
#include <string>

/**
 * @brief Comando MKDISK
 * Crea un archivo binario que simulará un disco duro virtual.
 * El archivo tendrá extensión .mia y su contenido inicial será 0s binarios.
 */
class MkdiskCommand : public Command {
public:
    /**
     * @brief Constructor
     */
    MkdiskCommand();
    
    /**
     * @brief Destructor
     */
    ~MkdiskCommand();
    
    /**
     * @brief Ejecuta el comando MKDISK
     * Crea un disco virtual con los parámetros especificados
     */
    void execute() override;
    
    /**
     * @brief Obtiene el nombre del comando
     * @return "mkdisk"
     */
    std::string getName() const override;

private:
    /**
     * @brief Valida que todos los parámetros requeridos estén presentes
     * @return true si los parámetros son válidos
     */
    bool validateParameters();
    
    /**
     * @brief Obtiene el tamaño del disco en bytes
     * @return Tamaño en bytes
     */
    long long getSizeInBytes();
    
    /**
     * @brief Crea los directorios necesarios para la ruta del disco
     * @param path Ruta completa del archivo
     * @return true si los directorios se crearon exitosamente
     */
    bool createDirectories(const std::string& path);
    
    /**
     * @brief Crea el archivo del disco con el tamaño especificado
     * @param path Ruta del archivo
     * @param sizeInBytes Tamaño del disco en bytes
     * @return true si el archivo se creó exitosamente
     */
    bool createDiskFile(const std::string& path, long long sizeInBytes);
    
    /**
     * @brief Crea e inicializa el MBR del disco
     * @param path Ruta del archivo del disco
     * @param sizeInBytes Tamaño del disco en bytes
     * @param fit Tipo de ajuste (B/F/W)
     * @return true si el MBR se escribió exitosamente
     */
    bool writeMBR(const std::string& path, long long sizeInBytes, char fit);
};

#endif // MKDISKCOMMAND_H
