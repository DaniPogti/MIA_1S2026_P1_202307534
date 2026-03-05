#ifndef MOUNTEDCOMMAND_H
#define MOUNTEDCOMMAND_H

#include "Command.h"

/**
 * @brief Comando MOUNTED
 */
class MountedCommand : public Command {
public:
    void execute() override;
    std::string getName() const override { return "mounted"; }
};

#endif // MOUNTEDCOMMAND_H
