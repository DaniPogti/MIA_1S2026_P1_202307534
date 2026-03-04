#ifndef FDISK_COMMAND_H
#define FDISK_COMMAND_H

#include "Command.h"
#include "structures/MBR.h"
#include "structures/Partition.h"
#include "structures/EBR.h"
#include <string>

/**
 * @brief Comando FDISK - Administración de particiones en discos virtuales
 * 
 * Este comando permite crear, eliminar y modificar particiones dentro de archivos .mia
 * Soporta particiones primarias, extendidas y lógicas con algoritmos de ajuste.
 * 
 * Parámetros:
 *   -size (obligatorio al crear): Tamaño de la partición
 *   -unit (opcional): B/K/M (default K)
 *   -path (obligatorio): Ruta del archivo .mia
 *   -type (opcional): P/E/L (default P)
 *   -fit (opcional): BF/FF/WF (default WF)
 *   -name (obligatorio): Nombre único de la partición
 * 
 * Restricciones:
 *   - Máximo 4 particiones primarias + extendida
 *   - Solo 1 partición extendida por disco
 *   - Particiones lógicas solo dentro de extendida
 * 
 * Ejemplo:
 *   fdisk -size=300 -path=/home/Disco1.mia -name=Particion1
 *   fdisk -type=E -size=500 -unit=K -path=/home/Disco1.mia -name=ExtPartition
 *   fdisk -type=L -size=100 -fit=BF -path=/home/Disco1.mia -name=LogicPartition1
 */
class FdiskCommand : public Command {
public:
    /**
     * @brief Constructor
     */
    FdiskCommand();
    
    /**
     * @brief Destructor
     */
    ~FdiskCommand();
    
    /**
     * @brief Ejecuta el comando FDISK
     */
    void execute() override;
    
    /**
     * @brief Obtiene el nombre del comando
     * @return "fdisk"
     */
    std::string getName() const override;
    
private:
    /**
     * @brief Valida los parámetros del comando
     * @return true si los parámetros son válidos
     */
    bool validateParameters();
    
    /**
     * @brief Obtiene el tamaño en bytes según unit
     * @return Tamaño en bytes, -1 si hay error
     */
    long long getSizeInBytes();
    
    /**
     * @brief Crea una nueva partición en el disco
     * @param path Ruta del archivo .mia
     */
    void createPartition(const std::string& path);
    
    /**
     * @brief Crea una partición primaria
     * @param path Ruta del archivo
     * @param mbr MBR del disco
     * @param sizeBytes Tamaño en bytes
     * @param fit Algoritmo de ajuste
     * @param name Nombre de la partición
     * @return true si se creó exitosamente
     */
    bool createPrimaryPartition(const std::string& path, MBR& mbr, 
                                long long sizeBytes, char fit, const std::string& name);
    
    /**
     * @brief Crea una partición extendida
     * @param path Ruta del archivo
     * @param mbr MBR del disco
     * @param sizeBytes Tamaño en bytes
     * @param fit Algoritmo de ajuste
     * @param name Nombre de la partición
     * @return true si se creó exitosamente
     */
    bool createExtendedPartition(const std::string& path, MBR& mbr,
                                 long long sizeBytes, char fit, const std::string& name);
    
    /**
     * @brief Crea una partición lógica dentro de la extendida
     * @param path Ruta del archivo
     * @param mbr MBR del disco
     * @param sizeBytes Tamaño en bytes
     * @param fit Algoritmo de ajuste
     * @param name Nombre de la partición
     * @return true si se creó exitosamente
     */
    bool createLogicalPartition(const std::string& path, MBR& mbr,
                                long long sizeBytes, char fit, const std::string& name);
    
    /**
     * @brief Encuentra espacio libre para una partición usando First Fit
     * @param mbr MBR del disco
     * @param sizeBytes Tamaño necesario
     * @param diskSize Tamaño total del disco
     * @param start Posición de inicio (output)
     * @return true si se encontró espacio
     */
    bool findSpaceFirstFit(const MBR& mbr, long long sizeBytes, long long diskSize, 
                          long long& start);
    
    /**
     * @brief Encuentra espacio libre usando Best Fit
     * @param mbr MBR del disco
     * @param sizeBytes Tamaño necesario
     * @param diskSize Tamaño total del disco
     * @param start Posición de inicio (output)
     * @return true si se encontró espacio
     */
    bool findSpaceBestFit(const MBR& mbr, long long sizeBytes, long long diskSize,
                         long long& start);
    
    /**
     * @brief Encuentra espacio libre usando Worst Fit
     * @param mbr MBR del disco
     * @param sizeBytes Tamaño necesario
     * @param diskSize Tamaño total del disco
     * @param start Posición de inicio (output)
     * @return true si se encontró espacio
     */
    bool findSpaceWorstFit(const MBR& mbr, long long sizeBytes, long long diskSize,
                          long long& start);
    
    /**
     * @brief Verifica si existe una partición con el nombre dado
     * @param mbr MBR del disco
     * @param name Nombre a buscar
     * @return true si ya existe
     */
    bool partitionNameExists(const MBR& mbr, const std::string& name);
    
    /**
     * @brief Cuenta las particiones primarias y extendidas
     * @param mbr MBR del disco
     * @return Número de particiones primarias + extendida
     */
    int countPrimaryAndExtended(const MBR& mbr);
    
    /**
     * @brief Verifica si ya existe una partición extendida
     * @param mbr MBR del disco
     * @return true si existe extendida
     */
    bool hasExtendedPartition(const MBR& mbr);
    
    /**
     * @brief Lee el MBR de un archivo .mia
     * @param path Ruta del archivo
     * @param mbr MBR a llenar (output)
     * @return true si se leyó correctamente
     */
    bool readMBR(const std::string& path, MBR& mbr);
    
    /**
     * @brief Escribe el MBR en un archivo .mia
     * @param path Ruta del archivo
     * @param mbr MBR a escribir
     * @return true si se escribió correctamente
     */
    bool writeMBR(const std::string& path, const MBR& mbr);
    
    /**
     * @brief Obtiene el tamaño del archivo en bytes
     * @param path Ruta del archivo
     * @return Tamaño en bytes, -1 si hay error
     */
    long long getFileSize(const std::string& path);
};

#endif // FDISK_COMMAND_H
