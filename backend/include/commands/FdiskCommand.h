#ifndef FDISK_COMMAND_H
#define FDISK_COMMAND_H

#include "Command.h"
#include "structures/MBR.h"
#include "structures/Partition.h"
#include "structures/EBR.h"
#include <string>

/**
 * @brief Comando FDISK crear eliminar modificar particiones 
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
     * @brief 
     * @return 
     */
    bool validateParameters();
    
    /**
     * @brief 
     * @return 
     */
    long long getSizeInBytes();
    
    /**
     * @brief Crea una nueva partición disco
     * @param path Ruta del archivo
     */
    void createPartition(const std::string& path);
    
    /**
     * @brief Crea partición primaria
     * @param path 
     * @param mbr 
     * @param sizeBytes 
     * @param fit 
     * @param name 
     * @return 
     */
    bool createPrimaryPartition(const std::string& path, MBR& mbr, 
                                long long sizeBytes, char fit, const std::string& name);
    
    /**
     * @brief Crea partición extendida
     * @param path 
     * @param mbr 
     * @param sizeBytes 
     * @param fit 
     * @param name 
     * @return 
     */
    bool createExtendedPartition(const std::string& path, MBR& mbr,
                                 long long sizeBytes, char fit, const std::string& name);
    
    /**
     * @brief Crea partición lógica 
     * @param path 
     * @param mbr 
     * @param sizeBytes 
     * @param fit 
     * @param name 
     * @return 
     */
    bool createLogicalPartition(const std::string& path, MBR& mbr,
                                long long sizeBytes, char fit, const std::string& name);
    
    /**
     * @brief First Fit
     * @param mbr 
     * @param sizeBytes 
     * @param diskSize 
     * @param start 
     * @return 
     */
    bool findSpaceFirstFit(const MBR& mbr, long long sizeBytes, long long diskSize, 
                          long long& start);
    
    /**
     * @brief Best Fit
     * @param mbr 
     * @param sizeBytes 
     * @param diskSize 
     * @param start 
     * @return 
     */
    bool findSpaceBestFit(const MBR& mbr, long long sizeBytes, long long diskSize,
                         long long& start);
    
    /**
     * @brief Fit
     * @param mbr 
     * @param sizeBytes 
     * @param diskSize 
     * @param start 
     * @return 
     */
    bool findSpaceWorstFit(const MBR& mbr, long long sizeBytes, long long diskSize,
                          long long& start);
    
    /**
     * @brief Verifica si existe partición
     * @param mbr 
     * @param name 
     * @return 
     */
    bool partitionNameExists(const MBR& mbr, const std::string& name);
    
    /**
     * @brief Cuenta particiones primarias extendidas
     * @param mbr 
     * @return 
     */
    int countPrimaryAndExtended(const MBR& mbr);
    
    /**
     * @brief Verifica si existe partición extendida
     * @param mbr 
     * @return 
     */
    bool hasExtendedPartition(const MBR& mbr);
    
    /**
     * @brief Lee el MBR
     * @param path 
     * @param mbr 
     * @return 
     */
    bool readMBR(const std::string& path, MBR& mbr);
    
    /**
     * @brief 
     * @param path 
     * @param mbr 
     * @return 
     */
    bool writeMBR(const std::string& path, const MBR& mbr);
    
    /**
     * @brief Obtiene tamaño del archivo 
     * @param path 
     */
    long long getFileSize(const std::string& path);
};

#endif // FDISK_COMMAND_H
