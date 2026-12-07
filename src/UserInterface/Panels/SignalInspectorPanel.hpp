#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "../../Database/DatabaseManager.hpp"
#include "../../Project/Signal.hpp"

class SignalInspectorPanel {
private:
    int64_t selected_message_id = -1;
    int64_t selected_signal_id = -1;
    double test_physical_val = 0.0;
    uint64_t test_raw_val = 0;
    std::string last_db_error;
    std::map<int64_t, SignalDataType> float_type_overrides;

    void resolveEffectiveDataType(Signal& sig) const;
    bool renderBitGrid(DatabaseManager& db, const MessageInfo& message, const std::vector<Signal>& signals);
    bool renderSignalDetails(DatabaseManager& db, const MessageInfo& message, const Signal& signal);

public:
    // Returns true if the database was modified during this frame.
    bool render(DatabaseManager& db, bool* p_open = nullptr);
    void resetSelection();
};
