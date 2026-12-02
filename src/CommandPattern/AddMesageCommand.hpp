#include "../CommandPattern/ICommand.hpp"
#include "../Project/NetworkProject.hpp"
#include "../Project/Message.hpp"

class AddMessageCommand: public ICommand{
    NetworkProject& project;
    Message message;
    int64_t generated_id;

public:
    bool execute() override;
    bool undo() override;
};