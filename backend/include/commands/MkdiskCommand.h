#ifndef MKDISKCOMMAND_H
#define MKDISKCOMMAND_H

#include "Command.h"
#include <string>

/**
 * @brief Comando MKDISK
 * 
 * 
 */
class MkdiskCommand : public Command {
public:
    /**
     * @brief 
     */
    MkdiskCommand();
    
    /**
     * @brief 
     */
    ~MkdiskCommand();
    
    /**
     * @brief 
     */
    void execute() override;
    
    /**
     * @brief 
     * @return 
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
     * @brief 
     * @param path 
     * @return 
     */
    bool createDirectories(const std::string& path);
    
    /**
     * @brief 
     * @param path 
     * @param sizeInBytes 
     * @return 
     */
    bool createDiskFile(const std::string& path, long long sizeInBytes);
    
    /**
     * @brief 
     * @param path 
     * @param sizeInBytes 
     * @param fit 
     * @return 
     */
    bool writeMBR(const std::string& path, long long sizeInBytes, char fit);
};

#endif // MKDISKCOMMAND_H
