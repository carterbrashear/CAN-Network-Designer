#include "../CommandPattern/ICommand.hpp"
#include "../Project/NetworkProject.hpp"

class ConnectDeviceBusCommand: public ICommand{
    NetworkProject& project;
    int64_t device_id, bus_id;

public:
    bool execute() override;
    bool undo() override;
};