#ifndef MKFILECOMMAND_H
#define MKFILECOMMAND_H

#include "commands/Command.h"

/**
 * @brief MKFILE
 */
class MkfileCommand : public Command {
public:
    std::string getName() const override { return "mkfile"; }
    void execute() override;
private:
    bool validateParameters();
};

#endif // MKFILECOMMAND_H
