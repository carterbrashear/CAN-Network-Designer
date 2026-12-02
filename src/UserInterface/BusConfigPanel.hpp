#include <cstdint>
#include "../Project/NetworkProject.hpp"
#include "../CommandPattern/CommandStack.hpp"

class BusConfigPanel{
    int64_t selected_bud_id;

public:
    void bRender(NetworkProject& project, CommandStack& commands);
};