#pragma once
#include "Window.hpp"
//added for demo
#include <optional>
#include <filesystem>
#include <string>
#include <vector>
#include "../Project/FileOpener.hpp"
#include "../Database/DatabaseManager.hpp"
#include "../Error/Error.hpp"
#include "../Project/DBCExporter.hpp"
#include "Panels/SignalInspectorPanel.hpp"
#include "Panels/NetworkEditorPanel.hpp"

namespace fs = std::filesystem;

class UserInterface {
    static constexpr bool dark_mode = true;
    Window& window;
    //added for demo
    std::optional<fs::path> selectedDBPath;
    bool fileOpened = false;
    bool validFile = false;
    Error current_error;

    DatabaseManager db_manager;
    std::string loaded_db_path;
    std::vector<Device> cached_devices;
    std::vector<Bus> cached_buses;
    std::vector<MessageInfo> cached_messages;
    std::vector<SignalInfo> cached_signals;
    int selected_device_idx = 0;

    SignalInspectorPanel signal_inspector_panel;
    bool show_signal_editor = true;
    NetworkEditorPanel network_editor_panel;
    bool show_network_editor = true;

    void renderDatabaseInspector();
    void refreshCache();

    enum class dragMode { none, move, resize };

public:
    explicit UserInterface(Window& win) : window(win) {}

    void init() const;

    static void begin();
    void end() const;

    void homePanel();

    void DrawErrorPopup(string popup_id, string error_message);

    void deviceUI();

    ~UserInterface();
};
