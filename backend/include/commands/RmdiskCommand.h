#ifndef RMDISK_COMMAND_H
#define RMDISK_COMMAND_H

#include "Command.h"
#include <string>

/**
 * @brief Comando RMDISK - Elimina un archivo que representa un disco virtual
 * 
 * Este comando elimina archivos .mia que simulan discos duros virtuales.
 * 
 * Parámetros:
 *   -path (obligatorio): Ruta del archivo .mia a eliminar
 * 
 * Ejemplo:
 *   rmdisk -path="/home/user/Disco1.mia"
 */
class RmdiskCommand : public Command {
public:
    /**
     * @brief Constructor
     */
    RmdiskCommand();
    
    /**
     * @brief Destructor
     */
    ~RmdiskCommand();
    
    /**
     * @brief Ejecuta el comando RMDISK
     */
    void execute() override;
    
    /**
     * @brief Obtiene el nombre del comando
     * @return "rmdisk"
     */
    std::string getName() const override;
    
private:
    /**
     * @brief Valida los parámetros del comando
     * @return true si los parámetros son válidos, false en caso contrario
     */
    bool validateParameters();
    
    /**
     * @brief Verifica si un archivo existe
     * @param path Ruta del archivo a verificar
     * @return true si el archivo existe, false en caso contrario
     */
    bool fileExists(const std::string& path);
    
    /**
     * @brief Solicita confirmación al usuario para eliminar el disco
     * @param path Ruta del archivo a eliminar
     * @return true si el usuario confirma, false en caso contrario
     */
    bool confirmDeletion(const std::string& path);
};

#endif // RMDISK_COMMAND_H
