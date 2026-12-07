#include "NetworkEditorPanel.hpp"
#include <imgui.h>
#include <algorithm>
#include <cstdio>
#include <set>
#include "../Common/UiWidgets.hpp"

namespace {

std::string makeUniqueName(const std::string& prefix, const std::set<std::string>& existing) {
    for (size_t i = existing.size() + 1; i < existing.size() + 1000; ++i) {
        std::string candidate = prefix + std::to_string(i);
        if (existing.count(candidate) == 0) return candidate;
    }
    return prefix + "New";
}

Message toMessage(const MessageInfo& info) {
    Message m{};
    m.id = info.id;
    m.bus_id = info.bus_id;
    if (info.transmitter_id >= 0) m.transmitter_id = info.transmitter_id;
    m.can_id = info.can_id;
    m.is_extended = info.is_extended;
    m.is_fd = info.is_fd;
    m.dlc = static_cast<uint8_t>(info.dlc);
    m.name = info.name;
    m.cycle_time_ms = static_cast<uint32_t>(info.cycle_time_ms);
    m.comment = info.comment;
    return m;
}

bool isDeviceConnectedToBus(const Device& dev, int64_t bus_id) {
    return std::find(dev.connected_bus_ids.begin(), dev.connected_bus_ids.end(), bus_id)
           != dev.connected_bus_ids.end();
}

} // namespace

void NetworkEditorPanel::resetSelection() {
    selected_device_id = -1;
    selected_bus_id = -1;
    selected_message_id = -1;
    last_db_error.clear();
}

bool NetworkEditorPanel::render(DatabaseManager& db, bool* p_open) {
    bool db_modified = false;
    ImGui::SetNextWindowSize(ImVec2(780, 540), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Network Editor", p_open)) {
        ImGui::End();
        return false;
    }

    if (!db.isOpen()) {
        ImGui::TextDisabled("Open a database file to edit devices, buses, and messages.");
        ImGui::End();
        return false;
    }

    if (!last_db_error.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "Database Error: %s", last_db_error.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("Clear")) last_db_error.clear();
    }

    if (ImGui::BeginTabBar("NetworkEditorTabs")) {
        if (ImGui::BeginTabItem("Devices")) {
            if (renderDevicesTab(db)) db_modified = true;
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Buses")) {
            if (renderBusesTab(db)) db_modified = true;
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Messages")) {
            if (renderMessagesTab(db)) db_modified = true;
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
    return db_modified;
}

// ============================================================================
// Devices Tab
// ============================================================================
bool NetworkEditorPanel::renderDevicesTab(DatabaseManager& db) {
    bool db_modified = false;
    auto devices = db.getDevices();
    auto buses = db.getBuses();
    auto messages = db.getMessages();

    ImGui::Columns(2, "DeviceCols", true);
    ImGui::SetColumnWidth(0, 240.0f);

    if (ImGui::Button("+ Add Device")) {
        std::set<std::string> names;
        for (const auto& d : devices) names.insert(d.name);

        Device nd{};
        nd.name = makeUniqueName("ECU_", names);
        nd.pos_x = 100.0f;
        nd.pos_y = 100.0f;
        if (db.insertDevice(nd)) {
            selected_device_id = nd.id;
            last_db_error.clear();
            db_modified = true;
            devices = db.getDevices();
        } else {
            last_db_error = db.getLastError().getMessage();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("- Delete") && selected_device_id != -1) {
        if (db.deleteDevice(selected_device_id)) {
            selected_device_id = -1;
            last_db_error.clear();
            db_modified = true;
            devices = db.getDevices();
        } else {
            last_db_error = db.getLastError().getMessage();
        }
    }

    ImGui::BeginChild("DeviceList", ImVec2(0, -1), true);
    const Device* selected = nullptr;
    for (const auto& d : devices) {
        if (d.id == selected_device_id) selected = &d;
        char label[160];
        std::snprintf(label, sizeof(label), "%s##dev%lld", d.name.c_str(), static_cast<long long>(d.id));
        if (ImGui::Selectable(label, selected_device_id == d.id)) {
            selected_device_id = d.id;
            selected = &d;
        }
    }
    if (!selected && !devices.empty()) {
        selected = &devices.front();
        selected_device_id = selected->id;
    }
    ImGui::EndChild();

    ImGui::NextColumn();

    if (selected) {
        Device edited = *selected;
        bool changed = false;

        ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Device ID: %lld", static_cast<long long>(edited.id));
        ImGui::Separator();

        if (UiWidgets::inputTextOnCommit("Name", edited.name)) changed = true;

        float pos[2] = { edited.pos_x, edited.pos_y };
        ImGui::InputFloat2("Position (X, Y)", pos, "%.1f");
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            edited.pos_x = pos[0];
            edited.pos_y = pos[1];
            changed = true;
        }

        if (UiWidgets::inputMultilineOnCommit("Comment", edited.comment, ImVec2(-1, 55))) {
            changed = true;
        }

        ImGui::Separator();
        ImGui::Text("Connected Buses:");
        if (buses.empty()) {
            ImGui::TextDisabled("(No buses in database)");
        }
        for (const auto& bus : buses) {
            bool connected = isDeviceConnectedToBus(edited, bus.id);
            char cb_label[160];
            std::snprintf(cb_label, sizeof(cb_label), "%s##bus%lld", bus.name.c_str(), static_cast<long long>(bus.id));
            if (ImGui::Checkbox(cb_label, &connected)) {
                if (connected) {
                    edited.connected_bus_ids.push_back(bus.id);
                } else {
                    edited.connected_bus_ids.erase(
                        std::remove(edited.connected_bus_ids.begin(), edited.connected_bus_ids.end(), bus.id),
                        edited.connected_bus_ids.end());
                }
                changed = true;
            }
        }

        if (changed) {
            if (db.updateDevice(edited)) {
                last_db_error.clear();
                db_modified = true;
            } else {
                last_db_error = db.getLastError().getMessage();
            }
        }

        ImGui::Separator();
        ImGui::Text("Transmitted Messages:");
        bool has_tx_msgs = false;
        for (const auto& m : messages) {
            if (m.transmitter_id == edited.id) {
                has_tx_msgs = true;
                ImGui::BulletText("[0x%03X] %s", m.can_id, m.name.c_str());
                ImGui::SameLine();
                char unassign_btn[48];
                std::snprintf(unassign_btn, sizeof(unassign_btn), "Unassign##tx%lld", static_cast<long long>(m.id));
                if (ImGui::SmallButton(unassign_btn)) {
                    Message um = toMessage(m);
                    um.transmitter_id.reset();
                    if (db.updateMessage(um)) {
                        last_db_error.clear();
                        db_modified = true;
                    } else {
                        last_db_error = db.getLastError().getMessage();
                    }
                }
            }
        }
        if (!has_tx_msgs) {
            ImGui::TextDisabled("(None assigned)");
        }

        if (ImGui::BeginCombo("Assign Message to Transmit", "Select message...")) {
            for (const auto& m : messages) {
                if (m.transmitter_id == edited.id) continue;
                char item[192];
                std::snprintf(item, sizeof(item), "[0x%03X] %s##assign%lld",
                              m.can_id, m.name.c_str(), static_cast<long long>(m.id));
                if (ImGui::Selectable(item)) {
                    Message um = toMessage(m);
                    um.transmitter_id = edited.id;
                    if (db.updateMessage(um)) {
                        last_db_error.clear();
                        db_modified = true;
                    } else {
                        last_db_error = db.getLastError().getMessage();
                    }
                }
            }
            ImGui::EndCombo();
        }
    } else {
        ImGui::TextDisabled("No devices in database.");
    }

    ImGui::Columns(1);
    return db_modified;
}

// ============================================================================
// Buses Tab
// ============================================================================
bool NetworkEditorPanel::renderBusesTab(DatabaseManager& db) {
    bool db_modified = false;
    auto buses = db.getBuses();
    auto devices = db.getDevices();
    auto messages = db.getMessages();

    ImGui::Columns(2, "BusCols", true);
    ImGui::SetColumnWidth(0, 240.0f);

    if (ImGui::Button("+ Add Bus")) {
        std::set<std::string> names;
        for (const auto& b : buses) names.insert(b.name);

        Bus nb{};
        nb.name = makeUniqueName("CAN_Bus_", names);
        nb.nominal_bit_rate = 500000;
        nb.is_fd = false;
        nb.color = 0x3B82F6;
        if (db.insertBus(nb)) {
            selected_bus_id = nb.id;
            last_db_error.clear();
            db_modified = true;
            buses = db.getBuses();
        } else {
            last_db_error = db.getLastError().getMessage();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("- Delete") && selected_bus_id != -1) {
        if (db.deleteBus(selected_bus_id)) {
            selected_bus_id = -1;
            last_db_error.clear();
            db_modified = true;
            buses = db.getBuses();
        } else {
            last_db_error = db.getLastError().getMessage();
        }
    }

    ImGui::BeginChild("BusList", ImVec2(0, -1), true);
    const Bus* selected = nullptr;
    for (const auto& b : buses) {
        if (b.id == selected_bus_id) selected = &b;
        ImGui::PushID(static_cast<int>(b.id));
        ImGui::ColorButton("##col", UiWidgets::colorToImVec4(b.color), ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14));
        ImGui::SameLine();
        if (ImGui::Selectable(b.name.c_str(), selected_bus_id == b.id)) {
            selected_bus_id = b.id;
            selected = &b;
        }
        ImGui::PopID();
    }
    if (!selected && !buses.empty()) {
        selected = &buses.front();
        selected_bus_id = selected->id;
    }
    ImGui::EndChild();

    ImGui::NextColumn();

    if (selected) {
        Bus edited = *selected;
        bool changed = false;

        ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Bus ID: %lld", static_cast<long long>(edited.id));
        ImGui::Separator();

        if (UiWidgets::inputTextOnCommit("Name", edited.name)) changed = true;

        int rate = edited.nominal_bit_rate;
        if (UiWidgets::inputIntOnCommit("Nominal Bit Rate (bps)", rate, 10000, 10000000, 120.0f)) {
            edited.nominal_bit_rate = rate;
            changed = true;
        }

        if (ImGui::Checkbox("CAN FD Enabled", &edited.is_fd)) changed = true;
        if (UiWidgets::colorEdit3Rgb("Bus Color", edited.color)) changed = true;
        if (UiWidgets::inputMultilineOnCommit("Comment", edited.comment, ImVec2(-1, 55))) changed = true;

        if (changed) {
            if (db.updateBus(edited)) {
                last_db_error.clear();
                db_modified = true;
            } else {
                last_db_error = db.getLastError().getMessage();
            }
        }

        ImGui::Separator();
        ImGui::Text("Connected Devices:");
        if (devices.empty()) {
            ImGui::TextDisabled("(No devices in database)");
        }
        for (const auto& dev : devices) {
            bool connected = isDeviceConnectedToBus(dev, edited.id);
            char cb_label[160];
            std::snprintf(cb_label, sizeof(cb_label), "%s##devconn%lld", dev.name.c_str(), static_cast<long long>(dev.id));
            if (ImGui::Checkbox(cb_label, &connected)) {
                Device updated_dev = dev;
                if (connected) {
                    updated_dev.connected_bus_ids.push_back(edited.id);
                } else {
                    updated_dev.connected_bus_ids.erase(
                        std::remove(updated_dev.connected_bus_ids.begin(), updated_dev.connected_bus_ids.end(), edited.id),
                        updated_dev.connected_bus_ids.end());
                }
                if (db.updateDevice(updated_dev)) {
                    last_db_error.clear();
                    db_modified = true;
                } else {
                    last_db_error = db.getLastError().getMessage();
                }
            }
        }

        ImGui::Separator();
        ImGui::Text("Messages on this Bus:");
        bool has_bus_msgs = false;
        for (const auto& m : messages) {
            if (m.bus_id == edited.id) {
                has_bus_msgs = true;
                ImGui::BulletText("[0x%03X] %s (DLC %d)", m.can_id, m.name.c_str(), m.dlc);
            }
        }
        if (!has_bus_msgs) {
            ImGui::TextDisabled("(No messages on this bus)");
        }

        if (ImGui::BeginCombo("Move Existing Message Here", "Select message...")) {
            for (const auto& m : messages) {
                if (m.bus_id == edited.id) continue;
                char item[192];
                std::snprintf(item, sizeof(item), "[0x%03X] %s##move%lld",
                              m.can_id, m.name.c_str(), static_cast<long long>(m.id));
                if (ImGui::Selectable(item)) {
                    Message um = toMessage(m);
                    um.bus_id = edited.id;
                    if (db.updateMessage(um)) {
                        last_db_error.clear();
                        db_modified = true;
                    } else {
                        last_db_error = db.getLastError().getMessage();
                    }
                }
            }
            ImGui::EndCombo();
        }
    } else {
        ImGui::TextDisabled("No buses in database.");
    }

    ImGui::Columns(1);
    return db_modified;
}

// ============================================================================
// Messages Tab
// ============================================================================
bool NetworkEditorPanel::renderMessagesTab(DatabaseManager& db) {
    bool db_modified = false;
    auto messages = db.getMessages();
    auto buses = db.getBuses();
    auto devices = db.getDevices();

    ImGui::Columns(2, "MsgCols", true);
    ImGui::SetColumnWidth(0, 260.0f);

    if (buses.empty()) {
        ImGui::TextDisabled("Create a Bus first to add messages.");
    } else {
        if (ImGui::Button("+ Add Message")) {
            std::set<std::string> names;
            uint32_t next_can_id = 0x100;
            for (const auto& m : messages) {
                names.insert(m.name);
                if (m.can_id >= next_can_id) next_can_id = m.can_id + 1;
            }

            Message nm{};
            nm.bus_id = buses.front().id;
            nm.can_id = next_can_id;
            nm.dlc = 8;
            nm.name = makeUniqueName("Msg_", names);
            nm.cycle_time_ms = 100;
            if (db.insertMessage(nm)) {
                selected_message_id = nm.id;
                last_db_error.clear();
                db_modified = true;
                messages = db.getMessages();
            } else {
                last_db_error = db.getLastError().getMessage();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("- Delete") && selected_message_id != -1) {
            if (db.deleteMessage(selected_message_id)) {
                selected_message_id = -1;
                last_db_error.clear();
                db_modified = true;
                messages = db.getMessages();
            } else {
                last_db_error = db.getLastError().getMessage();
            }
        }
    }

    ImGui::BeginChild("MsgList", ImVec2(0, -1), true);
    const MessageInfo* selected = nullptr;
    for (const auto& m : messages) {
        if (m.id == selected_message_id) selected = &m;
        char label[192];
        std::snprintf(label, sizeof(label), "[0x%03X] %s##msg%lld", m.can_id, m.name.c_str(), static_cast<long long>(m.id));
        if (ImGui::Selectable(label, selected_message_id == m.id)) {
            selected_message_id = m.id;
            selected = &m;
        }
    }
    if (!selected && !messages.empty()) {
        selected = &messages.front();
        selected_message_id = selected->id;
    }
    ImGui::EndChild();

    ImGui::NextColumn();

    if (selected) {
        Message edited = toMessage(*selected);
        bool changed = false;

        ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Message ID: %lld", static_cast<long long>(edited.id));
        ImGui::Separator();

        if (UiWidgets::inputTextOnCommit("Name", edited.name)) changed = true;
        if (UiWidgets::inputHexOnCommit("CAN ID (Hex)", edited.can_id, 100.0f)) changed = true;

        // Bus relationship selector
        std::string current_bus_name = "Unknown";
        for (const auto& b : buses) {
            if (b.id == edited.bus_id) { current_bus_name = b.name; break; }
        }
        if (ImGui::BeginCombo("On Bus", current_bus_name.c_str())) {
            for (const auto& b : buses) {
                bool is_sel = (b.id == edited.bus_id);
                if (ImGui::Selectable(b.name.c_str(), is_sel)) {
                    edited.bus_id = b.id;
                    changed = true;
                }
                if (is_sel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        // Transmitter ECU relationship selector
        std::string current_tx_name = "(Unassigned)";
        const Device* tx_dev = nullptr;
        if (edited.transmitter_id.has_value()) {
            for (const auto& d : devices) {
                if (d.id == *edited.transmitter_id) {
                    current_tx_name = d.name;
                    tx_dev = &d;
                    break;
                }
            }
        }
        if (ImGui::BeginCombo("Transmitter ECU", current_tx_name.c_str())) {
            if (ImGui::Selectable("(Unassigned)", !edited.transmitter_id.has_value())) {
                edited.transmitter_id.reset();
                changed = true;
            }
            for (const auto& d : devices) {
                bool is_sel = (edited.transmitter_id.has_value() && *edited.transmitter_id == d.id);
                if (ImGui::Selectable(d.name.c_str(), is_sel)) {
                    edited.transmitter_id = d.id;
                    changed = true;
                }
                if (is_sel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        if (tx_dev && !isDeviceConnectedToBus(*tx_dev, edited.bus_id)) {
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "Note: '%s' is not connected to '%s'.",
                               tx_dev->name.c_str(), current_bus_name.c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton("Connect Now")) {
                Device updated_dev = *tx_dev;
                updated_dev.connected_bus_ids.push_back(edited.bus_id);
                if (db.updateDevice(updated_dev)) {
                    last_db_error.clear();
                    db_modified = true;
                } else {
                    last_db_error = db.getLastError().getMessage();
                }
            }
        }

        if (ImGui::Checkbox("Extended ID (29-bit)", &edited.is_extended)) changed = true;
        ImGui::SameLine();
        if (ImGui::Checkbox("CAN FD", &edited.is_fd)) changed = true;

        int dlc_val = static_cast<int>(edited.dlc);
        if (UiWidgets::inputIntOnCommit("DLC (Bytes: 0-8 or FD 12..64)", dlc_val, 0, edited.is_fd ? 64 : 8, 80.0f)) {
            edited.dlc = static_cast<uint8_t>(dlc_val);
            changed = true;
        }

        int cycle_val = static_cast<int>(edited.cycle_time_ms);
        if (UiWidgets::inputIntOnCommit("Cycle Time (ms)", cycle_val, 0, 1000000, 100.0f)) {
            edited.cycle_time_ms = static_cast<uint32_t>(cycle_val);
            changed = true;
        }

        if (UiWidgets::inputMultilineOnCommit("Comment", edited.comment, ImVec2(-1, 55))) changed = true;

        if (changed) {
            if (db.updateMessage(edited)) {
                last_db_error.clear();
                db_modified = true;
            } else {
                last_db_error = db.getLastError().getMessage();
            }
        }

        auto msg_signals = db.getSignalsForMessage(edited.id);
        ImGui::Separator();
        ImGui::Text("Signals in Message (%zu):", msg_signals.size());
        if (msg_signals.empty()) {
            ImGui::TextDisabled("(None - use Window -> Signal Editor to add signals)");
        } else {
            for (const auto& s : msg_signals) {
                ImGui::BulletText("%s [%u..%u] (%u bits)",
                                  s.name.c_str(), s.start_bit, s.start_bit + s.bit_length - 1, s.bit_length);
            }
        }
    } else {
        ImGui::TextDisabled("No messages in database.");
    }

    ImGui::Columns(1);
    return db_modified;
}
