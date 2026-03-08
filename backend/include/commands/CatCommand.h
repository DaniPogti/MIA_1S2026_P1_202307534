#ifndef CATCOMMAND_H
#define CATCOMMAND_H

#include "commands/Command.h"

/**
 * @brief CAT
 */
class CatCommand : public Command {
public:
    std::string getName() const override { return "cat"; }
    void execute() override;
private:
    bool validateParameters();
};

#endif // CATCOMMAND_H
