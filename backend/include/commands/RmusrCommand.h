#ifndef RMUSR_COMMAND_H
#define RMUSR_COMMAND_H
#include "commands/Command.h"
class RmusrCommand : public Command {
public:
    std::string getName() const override { return "rmusr"; }
    void execute() override;
};
#endif
