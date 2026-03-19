#ifndef MOUNTCOMMAND_H
#define MOUNTCOMMAND_H

#include "Command.h"
#include "structures/MBR.h"
#include "structures/EBR.h"
#include <string>
#include <fstream>

/**
 * @brief Comando MOUNT
 */
class MountCommand : public Command {
public:
    void execute() override;
    std::string getName() const override { return "mount"; }

private:
    bool validateParameters();
    bool findLogicalPartitionByName(std::fstream& diskFile, const MBR& mbr,
                                    const std::string& name, EBR& outEbr,
                                    std::streampos& outEbrPos);
};

#endif // MOUNTCOMMAND_H
