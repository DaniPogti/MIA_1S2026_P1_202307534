#ifndef LOGIN_COMMAND_H
#define LOGIN_COMMAND_H
#include "commands/Command.h"
class LoginCommand : public Command {
public:
    std::string getName() const override { return "login"; }
    void execute() override;
private:
    bool validateParameters();
};
#endif
