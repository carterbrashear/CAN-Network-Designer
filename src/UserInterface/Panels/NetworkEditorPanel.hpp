#pragma once

#include <cstdint>
#include <string>
#include "../../Database/DatabaseManager.hpp"

class NetworkEditorPanel {
private:
    int64_t selected_device_id = -1;
    int64_t selected_bus_id = -1;
    int64_t selected_message_id = -1;
    std::string last_db_error;

    bool renderDevicesTab(DatabaseManager& db);
    bool renderBusesTab(DatabaseManager& db);
    bool renderMessagesTab(DatabaseManager& db);

public:
    // Returns true if the database was modified during this frame.
    bool render(DatabaseManager& db, bool* p_open = nullptr);
    void resetSelection();
};
