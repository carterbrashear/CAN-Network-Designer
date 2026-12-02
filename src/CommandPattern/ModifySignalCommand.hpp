#include "../CommandPattern/ICommand.hpp"
#include "../Project/NetworkProject.hpp"
#include "../Project/Signal.hpp"

class ModifySignalCommand: public ICommand{
    NetworkProject& project;
    int64_t signal_id;
    Signal old_state;
    Signal new_state;

public:
    bool execute() override;
    bool undo() override;
};