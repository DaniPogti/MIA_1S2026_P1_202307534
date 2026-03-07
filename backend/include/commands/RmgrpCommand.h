#ifndef RMGRP_COMMAND_H
#define RMGRP_COMMAND_H
#include "commands/Command.h"
class RmgrpCommand : public Command {
public:
    std::string getName() const override { return "rmgrp"; }
    void execute() override;
};
#endif
