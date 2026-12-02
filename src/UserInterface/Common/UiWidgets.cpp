#include "UiWidgets.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace UiWidgets {

void colorToFloat3(uint32_t rgb, float out[3]) {
    out[0] = ((rgb >> 16) & 0xFF) / 255.0f;
    out[1] = ((rgb >> 8) & 0xFF) / 255.0f;
    out[2] = (rgb & 0xFF) / 255.0f;
}

uint32_t float3ToColor(const float in[3]) {
    uint32_t r = static_cast<uint32_t>(std::clamp(in[0], 0.0f, 1.0f) * 255.0f);
    uint32_t g = static_cast<uint32_t>(std::clamp(in[1], 0.0f, 1.0f) * 255.0f);
    uint32_t b = static_cast<uint32_t>(std::clamp(in[2], 0.0f, 1.0f) * 255.0f);
    return (r << 16) | (g << 8) | b;
}

ImVec4 colorToImVec4(uint32_t rgb, float alpha) {
    return ImVec4(
        ((rgb >> 16) & 0xFF) / 255.0f,
        ((rgb >> 8) & 0xFF) / 255.0f,
        (rgb & 0xFF) / 255.0f,
        alpha
    );
}

ImU32 colorToImU32(uint32_t rgb, uint8_t alpha) {
    return IM_COL32((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, alpha);
}

bool inputTextOnCommit(const char* label, std::string& value, bool allow_empty, ImGuiInputTextFlags flags) {
    char buf[256];
    std::snprintf(buf, sizeof(buf), "%s", value.c_str());
    ImGui::InputText(label, buf, sizeof(buf), flags);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        std::string next(buf);
        if ((allow_empty || !next.empty()) && next != value) {
            value = std::move(next);
            return true;
        }
    }
    return false;
}

bool inputMultilineOnCommit(const char* label, std::string& value, ImVec2 size) {
    char buf[512];
    std::snprintf(buf, sizeof(buf), "%s", value.c_str());
    ImGui::InputTextMultiline(label, buf, sizeof(buf), size);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        std::string next(buf);
        if (next != value) {
            value = std::move(next);
            return true;
        }
    }
    return false;
}

bool inputHexOnCommit(const char* label, uint32_t& value, float width) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%X", value);
    ImGui::SetNextItemWidth(width);
    ImGui::InputText(label, buf, sizeof(buf), ImGuiInputTextFlags_CharsHexadecimal);
    if (ImGui::IsItemDeactivatedAfterEdit() && buf[0] != '\0') {
        uint32_t next = static_cast<uint32_t>(std::strtoul(buf, nullptr, 16));
        if (next != value) {
            value = next;
            return true;
        }
    }
    return false;
}

bool inputIntOnCommit(const char* label, int& value, int min_val, int max_val, float width) {
    int tmp = value;
    ImGui::SetNextItemWidth(width);
    ImGui::InputInt(label, &tmp, 0, 0);
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        tmp = std::clamp(tmp, min_val, max_val);
        if (tmp != value) {
            value = tmp;
            return true;
        }
    }
    return false;
}

bool inputDoubleOnCommit(const char* label, double& value, double step, double step_fast, const char* fmt) {
    double tmp = value;
    ImGui::InputDouble(label, &tmp, step, step_fast, fmt);
    if (ImGui::IsItemDeactivatedAfterEdit() && tmp != value) {
        value = tmp;
        return true;
    }
    return false;
}

bool colorEdit3Rgb(const char* label, uint32_t& rgb) {
    float col_f[3];
    colorToFloat3(rgb, col_f);
    if (ImGui::ColorEdit3(label, col_f)) {
        uint32_t next = float3ToColor(col_f);
        if (next != rgb) {
            rgb = next;
            return true;
        }
    }
    return false;
}

} // namespace UiWidgets
