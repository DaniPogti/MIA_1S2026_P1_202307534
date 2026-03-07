#ifndef MKGRP_COMMAND_H
#define MKGRP_COMMAND_H
#include "commands/Command.h"
class MkgrpCommand : public Command {
public:
    std::string getName() const override { return "mkgrp"; }
    void execute() override;
};
#endif
