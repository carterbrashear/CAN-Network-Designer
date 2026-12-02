#include<cstdint>
#include "../Project/NetworkProject.hpp"
#include "../CommandPattern/CommandStack.hpp"

class DeviceInspectorPanel{
    int64_t selected_device_id;

public:
    void dRender(NetworkProject& project, CommandStack& commands);
};