#include "../CommandPattern/ICommand.hpp"
#include "../Project/NetworkProject.hpp"

class MoveDeviceCommand: public ICommand{
    NetworkProject& project;
    int64_t device_id;
    float old_x, old_y;
    float new_x, new_y;

public:
    bool execute() override;
    bool undo() override;
};