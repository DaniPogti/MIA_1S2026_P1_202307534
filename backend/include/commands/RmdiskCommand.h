#ifndef RMDISK_COMMAND_H
#define RMDISK_COMMAND_H

#include "Command.h"
#include <string>

/**
 * @brief Comando RMDISK - Elimina un archivo que representa un disco virtual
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
     * @param path 
     * @return
     */
    bool fileExists(const std::string& path);
    
    /**
     * @brief 
     * @param path 
     * @return 
     */
    bool confirmDeletion(const std::string& path);
};

#endif // RMDISK_COMMAND_H
