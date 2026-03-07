#ifndef CHGRP_COMMAND_H
#define CHGRP_COMMAND_H
#include "commands/Command.h"
class ChgrpCommand : public Command {
public:
    std::string getName() const override { return "chgrp"; }
    void execute() override;
};
#endif
