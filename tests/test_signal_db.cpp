#include <cassert>
#include <cmath>
#include <filesystem>
#include <string>
#include "Database/DatabaseManager.hpp"
#include "Project/Signal.hpp"

int main() {
    namespace fs = std::filesystem;
    fs::path temp_db = fs::temp_directory_path() / "staging_signal_db_test.db";
    fs::remove(temp_db);

    DatabaseManager db;
    assert(db.createDemoDatabase(temp_db.string()));
    assert(db.isOpen());

    auto messages = db.getMessages();
    assert(!messages.empty());

    int64_t msg_id = messages[0].id;
    auto msg_opt = db.getMessageById(msg_id);
    assert(msg_opt.has_value());
    assert(msg_opt->id == msg_id);

    auto bus_opt = db.getBusById(msg_opt->bus_id);
    assert(bus_opt.has_value());

    if (msg_opt->transmitter_id >= 0) {
        auto dev_opt = db.getDeviceById(msg_opt->transmitter_id);
        assert(dev_opt.has_value());
    }

    // Insert a new signal on a message with free space (create a 1-bit or 8-bit signal on message 4 or last message)
    auto devices = db.getDevices();
    assert(!devices.empty());

    // Find a message with free bits
    int64_t target_msg_id = -1;
    uint16_t free_bit = 0;
    for (const auto& m : messages) {
        auto sigs = db.getSignalsForMessage(m.id);
        uint16_t max_bits = static_cast<uint16_t>(m.getPayloadBytes()) * 8;
        for (uint16_t b = 0; b + 8 <= max_bits; ++b) {
            bool used = false;
            for (const auto& s : sigs) {
                for (uint16_t ob : s.getOccupiedBits()) {
                    if (ob >= b && ob < b + 8) {
                        used = true;
                        break;
                    }
                }
                if (used) break;
            }
            if (!used) {
                target_msg_id = m.id;
                free_bit = b;
                break;
            }
        }
        if (target_msg_id != -1) break;
    }
    assert(target_msg_id != -1);

    Signal ns;
    ns.message_id = target_msg_id;
    ns.name = "Test_Sig_A";
    ns.applyDataType(SignalDataType::INT8);
    ns.start_bit = free_bit;
    ns.factor = 0.5;
    ns.offset = -10.0;
    ns.unit = "degC";
    ns.value_descriptions.push_back({0, 0, 0, "Cold"});
    ns.value_descriptions.push_back({0, 0, 1, "Warm"});
    ns.receiver_device_ids.push_back(devices[0].id);

    assert(db.insertSignal(ns));
    assert(ns.id > 0);

    auto fetched = db.getSignalById(ns.id);
    assert(fetched.has_value());
    assert(fetched->name == "Test_Sig_A");
    assert(fetched->bit_length == 8);
    assert(fetched->is_signed == true);
    assert(fetched->data_type == SignalDataType::INT8);
    assert(fetched->value_descriptions.size() == 2);
    assert(fetched->receiver_device_ids.size() == 1);

    // Update signal
    fetched->name = "Test_Sig_Updated";
    fetched->mux_type = MuxType::MULTIPLEXED;
    fetched->mux_value = 3;
    fetched->value_descriptions.pop_back();
    assert(db.updateSignal(*fetched));

    auto refetched = db.getSignalById(ns.id);
    assert(refetched.has_value());
    assert(refetched->name == "Test_Sig_Updated");
    assert(refetched->mux_type == MuxType::MULTIPLEXED);
    assert(refetched->mux_value.has_value() && *refetched->mux_value == 3);
    assert(refetched->value_descriptions.size() == 1);

    // Verify math
    uint64_t raw = refetched->physicalToRaw(5.0);
    double phys = refetched->rawToPhysical(raw);
    assert(std::abs(phys - 5.0) < 0.01);

    // Delete signal
    assert(db.deleteSignal(ns.id));
    assert(!db.getSignalById(ns.id).has_value());

    db.closeDatabase();
    fs::remove(temp_db);
    return 0;
}
