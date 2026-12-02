#pragma once

#include <imgui.h>
#include <cstdint>
#include <string>

namespace UiWidgets {

void colorToFloat3(uint32_t rgb, float out[3]);
uint32_t float3ToColor(const float in[3]);
ImVec4 colorToImVec4(uint32_t rgb, float alpha = 1.0f);
ImU32 colorToImU32(uint32_t rgb, uint8_t alpha = 255);

// Edits a string using a temporary buffer and returns true only when editing is committed (Enter / focus loss).
bool inputTextOnCommit(const char* label, std::string& value, bool allow_empty = false, ImGuiInputTextFlags flags = 0);

// Edits a multiline string and returns true only when editing is committed.
bool inputMultilineOnCommit(const char* label, std::string& value, ImVec2 size = ImVec2(-1, 50));

// Edits a hex uint32 CAN ID and returns true on commit.
bool inputHexOnCommit(const char* label, uint32_t& value, float width = 75.0f);

// Edits a clamped integer and returns true on commit.
bool inputIntOnCommit(const char* label, int& value, int min_val, int max_val, float width = 65.0f);

// Edits a double and returns true on commit.
bool inputDoubleOnCommit(const char* label, double& value, double step = 0.0, double step_fast = 0.0, const char* fmt = "%.4f");

// Renders an RGB color picker and returns true when changed.
bool colorEdit3Rgb(const char* label, uint32_t& rgb);

} // namespace UiWidgets
