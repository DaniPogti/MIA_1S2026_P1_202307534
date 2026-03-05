#ifndef MOUNTCOMMAND_H
#define MOUNTCOMMAND_H

#include "Command.h"
#include <string>

/**
 * @brief Comando MOUNT
 */
class MountCommand : public Command {
public:
    void execute() override;
    std::string getName() const override { return "mount"; }

private:
    bool validateParameters();
};

#endif // MOUNTCOMMAND_H
