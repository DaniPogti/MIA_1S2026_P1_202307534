#ifndef MKUSR_COMMAND_H
#define MKUSR_COMMAND_H
#include "commands/Command.h"
class MkusrCommand : public Command {
public:
    std::string getName() const override { return "mkusr"; }
    void execute() override;
};
#endif
