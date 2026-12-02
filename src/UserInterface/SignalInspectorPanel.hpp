#include <cstdint>
#include "../Project/Message.hpp"
#include "../Project/Signal.hpp"
#include "../Project/NetworkProject.hpp"
#include "../CommandPattern/CommandStack.hpp"

class SignalInspectorPanel{
    int64_t active_message_id, selected_signal_id;
    //private fns
private:
    void renderBitGrid(Message& message);
    void renderSignalDetails(Signal& signal);

public:
    void sRender(NetworkProject& project, CommandStack& commands);
};