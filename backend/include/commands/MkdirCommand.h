#ifndef MKDIRCOMMAND_H
#define MKDIRCOMMAND_H

#include "commands/Command.h"

/**
 * @brief MKDIR
 */
class MkdirCommand : public Command {
public:
    std::string getName() const override { return "mkdir"; }
    void execute() override;
private:
    bool validateParameters();
};

#endif // MKDIRCOMMAND_H
