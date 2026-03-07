#ifndef LOGOUT_COMMAND_H
#define LOGOUT_COMMAND_H
#include "commands/Command.h"
class LogoutCommand : public Command {
public:
    std::string getName() const override { return "logout"; }
    void execute() override;
};
#endif
