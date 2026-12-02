#include "DBCExporter.hpp"
#include <fstream>
#include <cstddef>

Error DBCExporter::exportBus(
    DatabaseManager& db, int64_t bus_id, const std::string& filepath) {
    //check that the filepath is vaild
    if (filepath.empty()) {
        return Error("DBC", 400, "Invalid file path.");
    }

    //get the information from the database
    auto buses = db.getBuses();
    auto messages = db.getMessages();
    auto signals = db.getSignals();
    auto devices = db.getDevices();

    //get the desired bus
    const Bus* selected_bus = nullptr;
    for (size_t i = 0; i < buses.size(); i++) {
        if (buses[i].id == bus_id) {
            selected_bus = &buses[i];
            break;
        }
    }
    if (selected_bus == nullptr) {
        return Error("DBC", 404, "Selected bus was not found.");
    }

    const Bus& bus = *selected_bus;

    //filter messages for ones related to the bus
    std::vector<MessageInfo> bus_messages;

    for (size_t i = 0; i < messages.size(); i++) {
        if (messages[i].bus_id == bus_id) {
            bus_messages.push_back(messages[i]);
        }
    }

    //filter the signals for ones related to the bus
    std::vector<SignalInfo> bus_signals;
    for (size_t i = 0; i < signals.size(); i++) {
        for (size_t j = 0; j < bus_messages.size(); j++) {
            if (signals[i].message_id == bus_messages[j].id) {
                bus_signals.push_back(signals[i]);
                break;
            }
        }
    }

    //filter the connected busses
    std::vector<Device> bus_devices;
    for (size_t i = 0; i < devices.size(); i++) {
        for (size_t j = 0; j < devices[i].connected_bus_ids.size(); j++) {
            if (devices[i].connected_bus_ids[j] == bus_id) {
                bus_devices.push_back(devices[i]);
                break;
            }
        }
    }


    //open output filepath
    std::ofstream file(filepath);
    if (!file.is_open()) {
        return Error("DBC", 501, "Could not open file for writing.");
    }

    //write the data to the dbc file

    //header
    file << "VERSION \"\""<<std::endl<<std::endl;
    file << "NS_ :" << std::endl << std::endl;
    file << "BS_:" << std::endl << std::endl;

    file << "BU_:";
    for (size_t i = 0; i < bus_devices.size(); i++) {
        file << " " << bus_devices[i].name;
    }
    file << std::endl<<std::endl;

    for (size_t i = 0; i < bus_messages.size(); i++) {
        const MessageInfo& message = bus_messages[i];
        file << "BO_ " << message.can_id << " " << message.name << ": " << message.dlc << " " << "Vector__XXX" << std::endl;
        for (size_t j = 0; j < bus_signals.size(); j++) {
            if (bus_signals[j].message_id != message.id) {
                continue;
            }
                const SignalInfo& signal = bus_signals[j];
                file << " SG_ " << signal.name << " : " << signal.start_bit << "|" << signal.bit_length << "@";
                if (signal.byte_order == 0) {
                    file << 1;
                }
                else {
                    file << 0;
                }
                if (signal.is_signed) {
                    file << "-";
                }
                else {
                    file << "+";
                }
                file << " (" << signal.factor << "," << signal.offset << ") " << "[" << signal.min_value << "|" << signal.max_value << "] " << "\"" << signal.unit << "\" " << "Vector__XXX" << std::endl;
        }
            file << std::endl;
    }

    file.close();
    if (file.fail()) {
        return Error("DBC", 502, "Failed while writing DBC file.");
    }
    //if everything worked return no error
    return Error("DBC", 0, "Bus successfully exported.");
}
