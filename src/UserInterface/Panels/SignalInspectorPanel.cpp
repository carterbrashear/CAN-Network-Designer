#include "SignalInspectorPanel.hpp"
#include <imgui.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <set>
#include "../Common/UiWidgets.hpp"

namespace {

const ImU32 SIGNAL_COLORS[] = {
    IM_COL32(59, 130, 246, 255),
    IM_COL32(239, 68, 68, 255),
    IM_COL32(34, 197, 94, 255),
    IM_COL32(245, 158, 11, 255),
    IM_COL32(168, 85, 247, 255),
    IM_COL32(236, 72, 153, 255),
    IM_COL32(20, 184, 166, 255),
    IM_COL32(249, 115, 22, 255),
    IM_COL32(99, 102, 241, 255),
    IM_COL32(132, 204, 22, 255),
    IM_COL32(14, 165, 233, 255),
    IM_COL32(217, 70, 239, 255),
};
constexpr size_t SIGNAL_COLOR_COUNT = sizeof(SIGNAL_COLORS) / sizeof(SIGNAL_COLORS[0]);

const char* C_DATATYPE_NAMES[] = {
    "Custom / Bitfield",
    "bool (1-bit)",
    "uint8_t (8-bit)",
    "int8_t (8-bit signed)",
    "uint16_t (16-bit)",
    "int16_t (16-bit signed)",
    "uint32_t (32-bit)",
    "int32_t (32-bit signed)",
    "uint64_t (64-bit)",
    "int64_t (64-bit signed)",
    "float (32-bit IEEE 754)",
    "double (64-bit IEEE 754)"
};
constexpr size_t C_DATATYPE_COUNT = sizeof(C_DATATYPE_NAMES) / sizeof(C_DATATYPE_NAMES[0]);

const Signal* findSignalInList(const std::vector<Signal>& signals, int64_t signal_id) {
    for (const auto& s : signals) {
        if (s.id == signal_id) return &s;
    }
    return nullptr;
}

std::string makeUniqueSignalName(const std::vector<Signal>& signals) {
    std::set<std::string> existing;
    for (const auto& s : signals) {
        existing.insert(s.name);
    }
    for (size_t idx = signals.size() + 1; idx < signals.size() + 1000; ++idx) {
        std::string candidate = "Sig_" + std::to_string(idx);
        if (existing.count(candidate) == 0) {
            return candidate;
        }
    }
    return "Sig_New";
}

uint16_t findFreeStartBit(const MessageInfo& msg, const std::vector<Signal>& signals, uint16_t bit_length) {
    uint16_t max_bits = static_cast<uint16_t>(msg.getPayloadBytes()) * 8;
    std::set<uint16_t> used_bits;
    for (const auto& s : signals) {
        for (uint16_t b : s.getOccupiedBits()) {
            used_bits.insert(b);
        }
    }

    for (uint16_t b = 0; b + bit_length <= max_bits; ++b) {
        bool fits = true;
        for (uint16_t offset = 0; offset < bit_length; ++offset) {
            if (used_bits.count(b + offset) > 0) {
                fits = false;
                break;
            }
        }
        if (fits) return b;
    }
    return 0;
}

} // namespace

void SignalInspectorPanel::resetSelection() {
    selected_message_id = -1;
    selected_signal_id = -1;
    last_db_error.clear();
    float_type_overrides.clear();
}

void SignalInspectorPanel::resolveEffectiveDataType(Signal& sig) const {
    auto it = float_type_overrides.find(sig.id);
    if (it != float_type_overrides.end()) {
        if ((it->second == SignalDataType::FLOAT32 && sig.bit_length == 32 && sig.is_signed) ||
            (it->second == SignalDataType::FLOAT64 && sig.bit_length == 64 && sig.is_signed)) {
            sig.data_type = it->second;
        }
    }
}

bool SignalInspectorPanel::render(DatabaseManager& db, bool* p_open) {
    bool db_modified = false;
    ImGui::SetNextWindowSize(ImVec2(880, 660), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Signal Editor", p_open)) {
        ImGui::End();
        return false;
    }

    if (!db.isOpen()) {
        ImGui::TextDisabled("Open a database file to inspect and edit signals.");
        ImGui::End();
        return false;
    }

    std::vector<MessageInfo> messages = db.getMessages();
    if (messages.empty()) {
        ImGui::TextDisabled("No messages found in the current database.");
        ImGui::End();
        return false;
    }

    // Ensure selected_message_id points to a valid message in the database
    int current_msg_idx = -1;
    for (size_t i = 0; i < messages.size(); ++i) {
        if (messages[i].id == selected_message_id) {
            current_msg_idx = static_cast<int>(i);
            break;
        }
    }
    if (current_msg_idx == -1) {
        current_msg_idx = 0;
        selected_message_id = messages[0].id;
        selected_signal_id = -1;
    }

    // Message selector dropdown
    const MessageInfo& current_msg = messages[current_msg_idx];
    char preview_buf[160];
    std::snprintf(preview_buf, sizeof(preview_buf), "%s (0x%03X, DLC %d)",
                  current_msg.name.c_str(), current_msg.can_id, current_msg.getPayloadBytes());
    ImGui::SetNextItemWidth(340.0f);
    if (ImGui::BeginCombo("Message", preview_buf)) {
        for (size_t i = 0; i < messages.size(); ++i) {
            const auto& m = messages[i];
            char item_buf[160];
            std::snprintf(item_buf, sizeof(item_buf), "%s (0x%03X, DLC %d)##%lld",
                          m.name.c_str(), m.can_id, m.getPayloadBytes(), static_cast<long long>(m.id));
            bool is_selected = (m.id == selected_message_id);
            if (ImGui::Selectable(item_buf, is_selected)) {
                selected_message_id = m.id;
                selected_signal_id = -1;
                last_db_error.clear();
            }
            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    auto msg_opt = db.getMessageById(selected_message_id);
    if (!msg_opt) {
        ImGui::TextDisabled("Selected message no longer exists.");
        ImGui::End();
        return false;
    }

    const MessageInfo& msg = *msg_opt;
    auto bus = db.getBusById(msg.bus_id);
    auto tx = (msg.transmitter_id >= 0) ? db.getDeviceById(msg.transmitter_id) : std::nullopt;

    ImGui::SameLine();
    ImGui::TextDisabled("| Bus: %s | Tx ECU: %s",
                        bus ? bus->name.c_str() : "None",
                        tx ? tx->name.c_str() : "Unassigned");

    if (!last_db_error.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "Database Error: %s", last_db_error.c_str());
    }

    ImGui::Separator();

    std::vector<Signal> signals = db.getSignalsForMessage(msg.id);
    for (auto& s : signals) {
        resolveEffectiveDataType(s);
    }

    if (!findSignalInList(signals, selected_signal_id)) {
        selected_signal_id = signals.empty() ? -1 : signals.front().id;
    }

    if (renderBitGrid(db, msg, signals)) {
        db_modified = true;
    }
    ImGui::Separator();

    // Refresh signals in case BitGrid inserted or modified a signal
    signals = db.getSignalsForMessage(msg.id);
    for (auto& s : signals) {
        resolveEffectiveDataType(s);
    }

    ImGui::Columns(2, "SignalSplitView", true);
    ImGui::Text("Signals in Message (%zu):", signals.size());
    if (ImGui::Button("+ Add Signal")) {
        Signal ns;
        ns.message_id = msg.id;
        ns.name = makeUniqueSignalName(signals);
        ns.applyDataType(SignalDataType::UINT8);
        ns.start_bit = findFreeStartBit(msg, signals, ns.bit_length);

        if (db.insertSignal(ns)) {
            selected_signal_id = ns.id;
            last_db_error.clear();
            db_modified = true;
            signals = db.getSignalsForMessage(msg.id);
            for (auto& s : signals) resolveEffectiveDataType(s);
        } else {
            last_db_error = db.getLastError().getMessage();
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("- Delete") && selected_signal_id != -1) {
        if (db.deleteSignal(selected_signal_id)) {
            float_type_overrides.erase(selected_signal_id);
            selected_signal_id = -1;
            last_db_error.clear();
            db_modified = true;
            signals = db.getSignalsForMessage(msg.id);
            for (auto& s : signals) resolveEffectiveDataType(s);
        } else {
            last_db_error = db.getLastError().getMessage();
        }
    }

    ImGui::BeginChild("SignalListChild", ImVec2(0, 320), true);
    for (size_t i = 0; i < signals.size(); ++i) {
        const auto& s = signals[i];
        ImU32 sig_col = SIGNAL_COLORS[i % SIGNAL_COLOR_COUNT];
        ImVec4 col_v4((sig_col >> 0 & 0xFF) / 255.0f, (sig_col >> 8 & 0xFF) / 255.0f, (sig_col >> 16 & 0xFF) / 255.0f, 1.0f);

        ImGui::PushID(static_cast<int>(s.id));
        ImGui::ColorButton("##ColorSwatch", col_v4, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoTooltip, ImVec2(14, 14));
        ImGui::SameLine();

        int dt_idx = static_cast<int>(s.data_type);
        const char* type_str = (dt_idx >= 0 && dt_idx < static_cast<int>(C_DATATYPE_COUNT)) ? C_DATATYPE_NAMES[dt_idx] : "custom";
        char label[160];
        std::snprintf(label, sizeof(label), "%s [%u..%u] (%s)", s.name.c_str(), s.start_bit, s.start_bit + s.bit_length - 1, type_str);
        if (ImGui::Selectable(label, selected_signal_id == s.id)) {
            selected_signal_id = s.id;
        }
        ImGui::PopID();
    }
    ImGui::EndChild();

    ImGui::NextColumn();

    const Signal* sig = findSignalInList(signals, selected_signal_id);
    if (sig) {
        if (renderSignalDetails(db, msg, *sig)) {
            db_modified = true;
        }
    } else {
        ImGui::TextDisabled("Select a signal to configure its C datatype and properties.");
    }

    ImGui::Columns(1);
    ImGui::End();
    return db_modified;
}

bool SignalInspectorPanel::renderBitGrid(DatabaseManager& db, const MessageInfo& message, const std::vector<Signal>& signals) {
    bool db_modified = false;
    uint8_t payload_bytes = message.getPayloadBytes();
    if (payload_bytes == 0) payload_bytes = 8;
    if (payload_bytes > 64) payload_bytes = 64;

    std::map<uint16_t, size_t> bit_to_sig_idx;
    for (size_t i = 0; i < signals.size(); ++i) {
        for (uint16_t b : signals[i].getOccupiedBits()) {
            bit_to_sig_idx[b] = i;
        }
    }

    const float cell_w = 34.0f;
    const float cell_h = 24.0f;
    const float header_col_w = 55.0f;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 start_pos = ImGui::GetCursorScreenPos();
    ImGuiIO& io = ImGui::GetIO();

    const Signal* active_sig = findSignalInList(signals, selected_signal_id);
    uint16_t active_req_len = active_sig ? active_sig->bit_length : 8;

    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Click any bit to place selected signal (%u bits for %s):",
                       active_req_len, active_sig ? C_DATATYPE_NAMES[static_cast<int>(active_sig->data_type)] : "signal");

    ImGui::SetCursorScreenPos(ImVec2(start_pos.x + header_col_w, start_pos.y + 20.0f));
    for (int col = 7; col >= 0; --col) {
        char buf[8];
        std::snprintf(buf, sizeof(buf), "b%d", col);
        ImGui::TextDisabled(" %s ", buf);
        if (col > 0) ImGui::SameLine(0.0f, cell_w - 24.0f);
    }

    float curr_y = start_pos.y + 42.0f;
    int hovered_bit = -1;

    for (uint8_t byte_idx = 0; byte_idx < payload_bytes; ++byte_idx) {
        ImGui::SetCursorScreenPos(ImVec2(start_pos.x, curr_y + 4.0f));
        ImGui::TextDisabled("Byte %d", byte_idx);

        for (int bit_col = 7; bit_col >= 0; --bit_col) {
            uint16_t bit_idx = static_cast<uint16_t>(byte_idx * 8 + bit_col);
            float cell_x = start_pos.x + header_col_w + (7 - bit_col) * (cell_w + 2.0f);
            float cell_y = curr_y;

            ImVec2 c_p0(cell_x, cell_y);
            ImVec2 c_p1(cell_x + cell_w, cell_y + cell_h);

            bool is_assigned = bit_to_sig_idx.count(bit_idx) > 0;
            size_t sig_idx = is_assigned ? bit_to_sig_idx[bit_idx] : 0;
            const Signal* owning_sig = is_assigned ? &signals[sig_idx] : nullptr;

            ImU32 cell_color = is_assigned ? SIGNAL_COLORS[sig_idx % SIGNAL_COLOR_COUNT] : IM_COL32(36, 40, 48, 255);
            if (owning_sig && owning_sig->id == selected_signal_id) {
                cell_color = IM_COL32(
                    std::min(255, static_cast<int>((cell_color >> 0 & 0xFF) * 1.35)),
                    std::min(255, static_cast<int>((cell_color >> 8 & 0xFF) * 1.35)),
                    std::min(255, static_cast<int>((cell_color >> 16 & 0xFF) * 1.35)),
                    255);
            }

            draw_list->AddRectFilled(c_p0, c_p1, cell_color, 3.0f);
            draw_list->AddRect(c_p0, c_p1,
                               (owning_sig && owning_sig->id == selected_signal_id)
                                   ? IM_COL32(255, 255, 255, 255)
                                   : IM_COL32(52, 58, 68, 200),
                               3.0f);

            char bit_num_str[8];
            std::snprintf(bit_num_str, sizeof(bit_num_str), "%u", bit_idx);
            ImVec2 txt_sz = ImGui::CalcTextSize(bit_num_str);
            draw_list->AddText(ImVec2(cell_x + (cell_w - txt_sz.x) * 0.5f, cell_y + (cell_h - txt_sz.y) * 0.5f),
                               is_assigned ? IM_COL32(255, 255, 255, 255) : IM_COL32(110, 120, 130, 200),
                               bit_num_str);

            bool cell_hovered = io.MousePos.x >= c_p0.x && io.MousePos.x <= c_p1.x &&
                                io.MousePos.y >= c_p0.y && io.MousePos.y <= c_p1.y;

            if (cell_hovered) {
                hovered_bit = bit_idx;
                draw_list->AddRect(c_p0, c_p1, IM_COL32(255, 255, 255, 255), 3.0f, 0, 2.0f);

                ImGui::BeginTooltip();
                ImGui::Text("Bit %u (Byte %d, Bit %d)", bit_idx, byte_idx, bit_col);
                if (owning_sig) {
                    ImGui::Separator();
                    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Signal: %s", owning_sig->name.c_str());
                    ImGui::Text("Datatype: %s (%u bits)", C_DATATYPE_NAMES[static_cast<int>(owning_sig->data_type)], owning_sig->bit_length);
                    ImGui::Text("Bits: [%u..%u]", owning_sig->start_bit, owning_sig->start_bit + owning_sig->bit_length - 1);
                } else if (active_sig) {
                    uint16_t max_b = static_cast<uint16_t>(payload_bytes) * 8;
                    if (bit_idx + active_req_len <= max_b) {
                        ImGui::TextColored(ImVec4(0.2f, 0.9f, 0.4f, 1.0f), "Click to place '%s' at [%u..%u] (%u bits)",
                                           active_sig->name.c_str(), bit_idx, bit_idx + active_req_len - 1, active_req_len);
                    } else {
                        ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "Cannot place: exceeds DLC (%u > %u bits)",
                                           bit_idx + active_req_len, max_b);
                    }
                }
                ImGui::EndTooltip();

                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                    if (owning_sig && owning_sig->id != selected_signal_id) {
                        selected_signal_id = owning_sig->id;
                    } else if (active_sig) {
                        uint16_t max_bits = static_cast<uint16_t>(payload_bytes) * 8;
                        if (bit_idx + active_sig->bit_length <= max_bits) {
                            Signal new_s = *active_sig;
                            new_s.start_bit = bit_idx;
                            if (db.updateSignal(new_s)) {
                                last_db_error.clear();
                                db_modified = true;
                            } else {
                                last_db_error = db.getLastError().getMessage();
                            }
                        }
                    } else if (!owning_sig) {
                        uint16_t max_bits = static_cast<uint16_t>(payload_bytes) * 8;
                        if (bit_idx + 8 <= max_bits) {
                            Signal ns;
                            ns.message_id = message.id;
                            ns.name = makeUniqueSignalName(signals);
                            ns.applyDataType(SignalDataType::UINT8);
                            ns.start_bit = bit_idx;
                            if (db.insertSignal(ns)) {
                                selected_signal_id = ns.id;
                                last_db_error.clear();
                                db_modified = true;
                            } else {
                                last_db_error = db.getLastError().getMessage();
                            }
                        }
                    }
                }
            }
        }
        curr_y += cell_h + 3.0f;
    }

    if (hovered_bit != -1 && active_sig && bit_to_sig_idx.count(hovered_bit) == 0) {
        uint16_t max_bits = static_cast<uint16_t>(payload_bytes) * 8;
        if (hovered_bit + active_req_len <= max_bits) {
            for (uint16_t b = hovered_bit; b < hovered_bit + active_req_len; ++b) {
                uint8_t by = static_cast<uint8_t>(b / 8);
                int bi = b % 8;
                float cx = start_pos.x + header_col_w + (7 - bi) * (cell_w + 2.0f);
                float cy = start_pos.y + 42.0f + by * (cell_h + 3.0f);
                draw_list->AddRect(ImVec2(cx, cy), ImVec2(cx + cell_w, cy + cell_h), IM_COL32(255, 230, 80, 180), 3.0f, 0, 2.0f);
            }
        }
    }

    ImGui::SetCursorScreenPos(ImVec2(start_pos.x, curr_y + 8.0f));
    ImGui::Dummy(ImVec2(header_col_w + 8 * (cell_w + 2.0f), 4.0f));
    return db_modified;
}

bool SignalInspectorPanel::renderSignalDetails(DatabaseManager& db, const MessageInfo& message, const Signal& signal) {
    bool db_modified = false;
    ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.5f, 1.0f), "Properties: %s", signal.name.c_str());
    ImGui::Separator();

    Signal modified = signal;
    bool changed = false;

    if (UiWidgets::inputTextOnCommit("Signal Name", modified.name)) {
        changed = true;
    }

    int current_dt = static_cast<int>(modified.data_type);
    if (ImGui::Combo("C Datatype", &current_dt, C_DATATYPE_NAMES, static_cast<int>(C_DATATYPE_COUNT))) {
        auto chosen_dt = static_cast<SignalDataType>(current_dt);
        modified.applyDataType(chosen_dt);
        if (chosen_dt == SignalDataType::FLOAT32 || chosen_dt == SignalDataType::FLOAT64) {
            float_type_overrides[modified.id] = chosen_dt;
        } else {
            float_type_overrides.erase(modified.id);
        }
        uint16_t max_bits = static_cast<uint16_t>(message.getPayloadBytes()) * 8;
        if (modified.start_bit + modified.bit_length > max_bits) {
            modified.start_bit = (max_bits >= modified.bit_length) ? (max_bits - modified.bit_length) : 0;
        }
        changed = true;
    }

    if (modified.data_type == SignalDataType::CUSTOM) {
        int bl = static_cast<int>(modified.bit_length);
        int max_bits = std::max(1, static_cast<int>(message.getPayloadBytes()) * 8);
        if (UiWidgets::inputIntOnCommit("Bit Length", bl, 1, max_bits, 80.0f)) {
            modified.bit_length = static_cast<uint16_t>(bl);
            if (modified.start_bit + modified.bit_length > max_bits) {
                modified.start_bit = static_cast<uint16_t>(max_bits - modified.bit_length);
            }
            changed = true;
        }
        ImGui::SameLine();
        if (ImGui::Checkbox("Signed", &modified.is_signed)) {
            changed = true;
        }
    }

    ImGui::Text("Bit Range: [%u..%u] (%u bits, %s)",
                modified.start_bit, modified.start_bit + modified.bit_length - 1,
                modified.bit_length, modified.is_signed ? "signed" : "unsigned");
    ImGui::TextDisabled("Click any bit in the BitGrid above to reposition.");

    const char* byte_orders[] = {"Intel (Little Endian)", "Motorola (Big Endian)"};
    int current_order = static_cast<int>(modified.byte_order);
    if (ImGui::Combo("Byte Order", &current_order, byte_orders, 2)) {
        modified.byte_order = static_cast<ByteOrder>(current_order);
        changed = true;
    }

    ImGui::Columns(2, "ScalingCols", false);
    if (UiWidgets::inputDoubleOnCommit("Factor", modified.factor, 0.01, 1.0, "%.4f")) changed = true;
    if (UiWidgets::inputDoubleOnCommit("Min Value", modified.min_value)) changed = true;
    ImGui::NextColumn();
    if (UiWidgets::inputDoubleOnCommit("Offset", modified.offset, 0.1, 1.0, "%.2f")) changed = true;
    if (UiWidgets::inputDoubleOnCommit("Max Value", modified.max_value)) changed = true;
    ImGui::Columns(1);

    if (UiWidgets::inputTextOnCommit("Physical Unit", modified.unit, true)) {
        changed = true;
    }

    const char* mux_types[] = {"Standard (No Mux)", "Multiplexer Switch (Master)", "Multiplexed (Slave)"};
    int current_mux = static_cast<int>(modified.mux_type);
    if (ImGui::Combo("Multiplex Type", &current_mux, mux_types, 3)) {
        modified.mux_type = static_cast<MuxType>(current_mux);
        if (modified.mux_type == MuxType::MULTIPLEXED && !modified.mux_value.has_value()) {
            modified.mux_value = 0;
        } else if (modified.mux_type != MuxType::MULTIPLEXED) {
            modified.mux_value.reset();
        }
        changed = true;
    }

    if (modified.mux_type == MuxType::MULTIPLEXED) {
        int mval = static_cast<int>(modified.mux_value.value_or(0));
        if (UiWidgets::inputIntOnCommit("Multiplexer State Value", mval, 0, 65535, 120.0f)) {
            modified.mux_value = static_cast<uint32_t>(mval);
            changed = true;
        }
    }

    if (ImGui::CollapsingHeader("Value Descriptions (Enums)")) {
        if (ImGui::Button("+ Add State")) {
            SignalValue sv;
            sv.raw_value = static_cast<int64_t>(modified.value_descriptions.size());
            sv.description = "State_" + std::to_string(sv.raw_value);
            modified.value_descriptions.push_back(sv);
            changed = true;
        }

        for (size_t i = 0; i < modified.value_descriptions.size(); ++i) {
            auto& vd = modified.value_descriptions[i];
            ImGui::PushID(static_cast<int>(i));

            int raw = static_cast<int>(vd.raw_value);
            if (UiWidgets::inputIntOnCommit("##raw", raw, -2147483647, 2147483647, 70.0f)) {
                vd.raw_value = raw;
                changed = true;
            }
            ImGui::SameLine();
            ImGui::SetNextItemWidth(150);
            if (UiWidgets::inputTextOnCommit("##desc", vd.description, true)) {
                changed = true;
            }
            ImGui::SameLine();
            if (ImGui::Button("X")) {
                modified.value_descriptions.erase(modified.value_descriptions.begin() + i);
                changed = true;
                ImGui::PopID();
                break;
            }
            ImGui::PopID();
        }
    }

    if (ImGui::CollapsingHeader("Receiver ECUs")) {
        std::vector<Device> devices = db.getDevices();
        for (const auto& dev : devices) {
            bool is_rcv = std::find(modified.receiver_device_ids.begin(), modified.receiver_device_ids.end(), dev.id) != modified.receiver_device_ids.end();
            if (ImGui::Checkbox(dev.name.c_str(), &is_rcv)) {
                if (is_rcv) {
                    modified.receiver_device_ids.push_back(dev.id);
                } else {
                    auto it = std::remove(modified.receiver_device_ids.begin(), modified.receiver_device_ids.end(), dev.id);
                    modified.receiver_device_ids.erase(it, modified.receiver_device_ids.end());
                }
                changed = true;
            }
        }
    }

    if (ImGui::CollapsingHeader("Live Value Calculator (C & CAN Physical)", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::InputDouble("Physical Input", &test_physical_val)) {
            test_raw_val = modified.physicalToRaw(test_physical_val);
        }
        if (modified.data_type == SignalDataType::FLOAT32) {
            float f_preview = 0.0f;
            uint32_t r32 = static_cast<uint32_t>(test_raw_val & 0xFFFFFFFF);
            std::memcpy(&f_preview, &r32, sizeof(float));
            ImGui::Text("=> Float32: %f | IEEE-754 Hex: 0x%08X", f_preview, r32);
        } else if (modified.data_type == SignalDataType::FLOAT64) {
            double d_preview = 0.0;
            std::memcpy(&d_preview, &test_raw_val, sizeof(double));
            ImGui::Text("=> Double64: %lf | IEEE-754 Hex: 0x%016lX", d_preview, test_raw_val);
        } else {
            ImGui::Text("=> Raw Decimal: %lu | Raw Hex: 0x%lX", test_raw_val, test_raw_val);
        }
        double calc_phys = modified.rawToPhysical(test_raw_val);
        ImGui::Text("=> Verified Physical: %.4f %s", calc_phys, modified.unit.c_str());
    }

    if (changed) {
        if (db.updateSignal(modified)) {
            last_db_error.clear();
            db_modified = true;
        } else {
            last_db_error = db.getLastError().getMessage();
        }
    }
    return db_modified;
}
