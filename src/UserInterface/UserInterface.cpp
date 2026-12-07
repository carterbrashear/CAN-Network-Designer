#include "UserInterface.hpp"

#include <iostream>
#include <algorithm>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <jetbrains_mono.h>
#include "Window.hpp"

//flag to disable docking, can be applied to any window
ImGuiWindowFlags dockFlag = ImGuiWindowFlags_NoDocking;

void UserInterface::init() const {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    io.Fonts->AddFontFromMemoryCompressedTTF(
        JetBrainsMono_compressed_data,
        JetBrainsMono_compressed_size,
        18.0f
    );

    if constexpr (dark_mode) {
        ImGui::StyleColorsDark();
    }
    else {
        ImGui::StyleColorsLight();
    }

    ImGui_ImplGlfw_InitForOpenGL(window.getWindow(), true);
    ImGui_ImplOpenGL3_Init("#version 330");
}

void UserInterface::begin() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGui::DockSpaceOverViewport();
}

void UserInterface::end() const {
    ImGui::Render();
    glViewport(0, 0, window.getWidth(), window.getHeight());
    glClearColor(0.12f, 0.12f, 0.14f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    ImGuiIO& io = ImGui::GetIO();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        GLFWwindow* backup_current_context = glfwGetCurrentContext();
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        glfwMakeContextCurrent(backup_current_context);
    }
}

bool loadButtonPressed = false;
void UserInterface::homePanel() {
    ImGuiViewport* mainWinSize= ImGui::GetMainViewport();

    //variables for dbc file exporting
    static std::optional<std::filesystem::path> pending_dbc_path = std::nullopt;
    static int64_t selected_bus_id = -1;
    static bool trigger_bus_modal = false;

    //menu bar for file, options, and view tabs
    if (ImGui::BeginMainMenuBar()) {
        if(ImGui::BeginMenu("File")){
            if(ImGui::MenuItem("Load Project")){
                loadButtonPressed = true;
            }
            ImGui::BeginDisabled(fileOpened);
            if (ImGui::MenuItem("Create New Project")) {
                selectedDBPath = getDBExportPath();
                if (!selectedDBPathVaild(selectedDBPath, current_error)) {
                    if(!db_manager.newProject(selectedDBPath->string())){
                        current_error=db_manager.getLastError();
                        ImGui::OpenPopup(current_error.getCodeID().c_str());
                    }else{
                        validFile = true;
                        loaded_db_path = selectedDBPath->string();
                        fileOpened = true;

                        cached_devices = db_manager.getDevices();
                        cached_buses = db_manager.getBuses();
                        cached_messages = db_manager.getMessages();
                        cached_signals = db_manager.getSignals();

                        selected_device_idx = 0;
                    }

                }
                else {
                    ImGui::OpenPopup(current_error.getCodeID().c_str());
                }
            }
            ImGui::EndDisabled();
            ImGui::BeginDisabled(!fileOpened);
            if (ImGui::BeginMenu("Save As")) {
                if (ImGui::MenuItem("DBC File (.dbc)")) {
                    auto dbc_path = getDBCExportPath();
                    if (!selectedDBCPathValid(dbc_path, current_error)) {
                        if (cached_buses.empty()) {
                            current_error = Error("DBC", 404, "No buses available in the open database.");
                            ImGui::OpenPopup(current_error.getCodeID().c_str());
                        }
                        else if (cached_buses.size() == 1) {
                            Error res = DBCExporter::exportBus(db_manager, cached_buses.front().id, dbc_path->string());
                            if (res.GetSeverity() != 0) {
                                current_error = res;
                                ImGui::OpenPopup(current_error.getCodeID().c_str());
                            }
                        }
                        else {
                            pending_dbc_path = dbc_path;
                            selected_bus_id = cached_buses.front().id;
                            trigger_bus_modal = true;
                        }
                    }
                    else {
                        ImGui::OpenPopup(current_error.getCodeID().c_str());
                    }
                }

                if (ImGui::MenuItem("Database File (.db)")) {
                    auto db_path = getDBExportPath();
                    if (!selectedDBPathVaild(db_path, current_error)) {
                        std::error_code ec;
                        std::filesystem::copy_file(
                            std::filesystem::path(loaded_db_path),
                            *db_path,
                            std::filesystem::copy_options::overwrite_existing,
                            ec
                        );
                        if (ec) {
                            current_error = Error("DB", 501, "Failed to export database: " + ec.message());
                            ImGui::OpenPopup(current_error.getCodeID().c_str());
                        }
                    }
                    else {
                        ImGui::OpenPopup(current_error.getCodeID().c_str());
                    }
                }

                ImGui::EndMenu();
            }
            ImGui::EndDisabled();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Options")) {
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            //can be used to view the database tables
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Window")){
            ImGui::MenuItem("Signal Editor", nullptr, &show_signal_editor);
            ImGui::MenuItem("Network Editor", nullptr, &show_network_editor);
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    if (trigger_bus_modal) {
        ImGui::OpenPopup("Select Bus for DBC Export");
        trigger_bus_modal = false;
    }

    if (ImGui::BeginPopupModal("Select Bus for DBC Export", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Select a bus to export:");
        ImGui::Separator();

        bool found_selected = false;
        for (const auto& bus : cached_buses) {
            if (bus.id == selected_bus_id) {
                found_selected = true;
            }
            std::string label = bus.name + " (ID: " + std::to_string(bus.id) + ", " +
                std::to_string(bus.nominal_bit_rate) + " bps)";
            if (ImGui::RadioButton(label.c_str(), selected_bus_id == bus.id)) {
                selected_bus_id = bus.id;
            }
        }
        if (!found_selected && !cached_buses.empty()) {
            selected_bus_id = cached_buses.front().id;
        }

        ImGui::Separator();
        if (ImGui::Button("Export", ImVec2(100, 0))) {
            if (pending_dbc_path.has_value()) {
                Error res = DBCExporter::exportBus(db_manager, selected_bus_id, pending_dbc_path->string());
                if (res.GetSeverity() != 0) {
                    current_error = res;
                    ImGui::OpenPopup(current_error.getCodeID().c_str());
                }
            }
            pending_dbc_path.reset();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100, 0))) {
            pending_dbc_path.reset();
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    //ImGui::SetNextWindowPos(ImVec2(mainViewport->WorkPos.x + (ImGui::GetWindowWidth() / 2), mainViewport->WorkPos.y + (ImGui::GetWindowHeight() / 8)));
    //ImGui::SetNextWindowSize(mainViewport->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.6f, 1.0f, 1.0f));

    //canvas window, cannot be moved, set as a specific size 
    ImGuiWindowFlags canvasWindowFlags=(ImGuiWindowFlags_MenuBar|ImGuiWindowFlags_NoBackground|
    ImGuiWindowFlags_NoCollapse);

    ImGui::SetNextWindowPos(ImVec2( mainWinSize->WorkPos.x+(mainWinSize->WorkSize.x/2), mainWinSize->WorkPos.y+(mainWinSize->WorkSize.y/8)),ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(mainWinSize->WorkSize.x, (mainWinSize->WorkSize.y)), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Canvas editor", nullptr, canvasWindowFlags)) {
        ImDrawList* canvDrawList = ImGui::GetWindowDrawList();
        ImVec2 canvWindPos = ImGui::GetWindowPos();
        ImVec2 canvWindSize = ImGui::GetWindowSize();

        ImVec2 canvasOffset(0.0f, 0.0f);
        ImVec2 canvRectMax = ImVec2(canvWindPos.x + canvWindSize.x, canvWindPos.y + canvWindSize.y);

        canvDrawList->AddRectFilled(canvWindPos, canvRectMax, IM_COL32(255, 255, 255, 255));
        canvDrawList->PushClipRect(canvWindPos, canvRectMax, true);

        static int activeDevNodeID = -1;
        static dragMode drag_mode = dragMode::none;
        const float resizeHandleSize = 12.0f;

        constexpr float devNodeSize = 80.0f;
        constexpr float devPadding = 4.0f;
        const float textWidth = devNodeSize - 2.0f * devPadding;

        if(!cached_devices.empty()){
            //caclulate centroid position of each bus based on the positions of every device connected to each one and render
            for(const auto& bus : cached_buses){
                std::vector<ImVec2> connectedDevicePositions;
                for(const auto& device : cached_devices){
                    const bool connected = std::find(
                        device.connected_bus_ids.begin(),
                        device.connected_bus_ids.end(),
                        bus.id
                    ) != device.connected_bus_ids.end();

                    if(connected){
                        connectedDevicePositions.emplace_back(
                            canvWindPos.x + device.pos_x + devNodeSize / 2.0f,
                            canvWindPos.y + device.pos_y + devNodeSize / 2.0f
                        );
                    }
                }
                if(connectedDevicePositions.empty()){
                    continue;
                }
                    ImVec2 centroid(0.0f, 0.0f);
                    for(const auto& pos : connectedDevicePositions){
                        centroid.x += pos.x;
                        centroid.y += pos.y;
                    }
                    centroid.x /= connectedDevicePositions.size();
                    centroid.y /= connectedDevicePositions.size();
                    // Draws lines in a graph like structure
                    for(const auto& pos : connectedDevicePositions){
                        canvDrawList->AddLine(centroid, pos, IM_COL32(173, 216, 230, 255), 2.0f);
                    }
                ImGui::PushID(bus.id);
                    // Draw the bus node at the centroid position
                    ImVec2 busNodeMin(centroid.x - devNodeSize / 2.0f, centroid.y - devNodeSize / 2.0f);
                    ImVec2 busNodeMax(centroid.x + devNodeSize / 2.0f, centroid.y + devNodeSize / 2.0f);
                    ImGui::SetCursorScreenPos(busNodeMin);
                    ImGui::InvisibleButton("bus_node", ImVec2(busNodeMax.x - busNodeMin.x, busNodeMax.y - busNodeMin.y));
                    canvDrawList->AddRectFilled(busNodeMin, busNodeMax, IM_COL32(173, 216, 230, 255), 6.0f);
                    canvDrawList->AddRect(busNodeMin, busNodeMax, IM_COL32(0, 191, 255, 255), 6.0f, 0, 1.5f);
                    
                    // Display bus name
                    ImGui::SetCursorScreenPos(ImVec2(busNodeMin.x + devPadding, busNodeMin.y + devPadding));
                    ImGui::PushTextWrapPos(ImGui::GetCursorPos().x + textWidth);
                    ImGui::TextUnformatted(bus.name.c_str());
                    ImGui::PopTextWrapPos();

                ImGui::PopID();
            }

            for (int i = 0; i < static_cast<int>(cached_devices.size()); i++) {
                ImGui::PushID(cached_devices[i].id);

                ImVec2 devNodeMin(canvWindPos.x + canvasOffset.x + cached_devices[i].pos_x, canvWindPos.y + canvasOffset.y + cached_devices[i].pos_y);
                ImVec2 devNodeMax(devNodeMin.x + devNodeSize, devNodeMin.y + devNodeSize);

                ImGui::SetCursorScreenPos(devNodeMin);
                ImGui::InvisibleButton("body", ImVec2(devNodeSize, devNodeSize));

                //menu for device to bus connections
                if (ImGui::BeginPopupContextItem("DeviceContextMenu", ImGuiPopupFlags_MouseButtonRight)) {
                    Device& device = cached_devices[i];
                    ImGui::Text("%s", device.name.c_str());
                    ImGui::Separator();
                    bool hasAvailableBuses = false;
                    for (int j = 0; j < static_cast<int>(cached_buses.size()); j++) {
                        bool connected = std::find(device.connected_bus_ids.begin(), device.connected_bus_ids.end(), cached_buses[j].id) != device.connected_bus_ids.end();
                        if (!connected) {
                            hasAvailableBuses = true;
                            break;
                        }
                    }

                    if (ImGui::BeginMenu("Connect to Bus", hasAvailableBuses)) {
                        for (int j = 0; j < static_cast<int>(cached_buses.size()); j++) {
                            bool connected = std::find(device.connected_bus_ids.begin(), device.connected_bus_ids.end(), cached_buses[j].id) != device.connected_bus_ids.end();
                            if (!connected) {
                                std::string label = cached_buses[j].name + " (ID: " +std::to_string(cached_buses[j].id) + ")";
                                if (ImGui::MenuItem(label.c_str())) {
                                    device.connected_bus_ids.push_back(cached_buses[j].id);
                                    if (!db_manager.updateDevice(device)) {
                                        //revert change if the database fails to update
                                        device.connected_bus_ids.pop_back();
                                        //set the error
                                        current_error = db_manager.getLastError();
                                    }
                                }
                            }
                        }
                        ImGui::EndMenu();
                    }

                    bool hasConnections = !device.connected_bus_ids.empty();
                    if (ImGui::BeginMenu("Remove Bus Connection", hasConnections)) {
                        //copy IDs so the original vector isn't modified during iteration
                        std::vector<int64_t> connectedBusIDs = device.connected_bus_ids;
                        for (int j = 0; j < static_cast<int>(connectedBusIDs.size()); j++) {
                            int64_t bus_id = connectedBusIDs[j];
                            int busIndex = -1;
                            //look for corresponding bus
                            for (int k = 0; k < static_cast<int>(cached_buses.size()); k++) {
                                if (cached_buses[k].id == bus_id) {
                                    busIndex = k;
                                    break;
                                }
                            }
                            if (busIndex != -1) {
                                std::string label = cached_buses[busIndex].name + " (ID: " + std::to_string(bus_id) + ")";
                                if (ImGui::MenuItem(label.c_str())) {
                                    int connectionIndex = -1;
                                    //look for connection in device
                                    for (int k = 0; k < static_cast<int>(device.connected_bus_ids.size()); k++) {
                                        if (device.connected_bus_ids[k] == bus_id) {
                                            connectionIndex = k;
                                            break;
                                        }
                                    }
                                    if (connectionIndex != -1) {

                                        //remove connection
                                        device.connected_bus_ids.erase(device.connected_bus_ids.begin() + connectionIndex);

                                        //save changes
                                        if (!db_manager.updateDevice(device)) {
                                            //undo if update fails
                                            device.connected_bus_ids.insert(device.connected_bus_ids.begin() + connectionIndex, bus_id);
                                            current_error = db_manager.getLastError();
                                        }
                                    }
                                }
                            }
                        }
                        ImGui::EndMenu();
                    }
                    ImGui::EndPopup();
                }
                //pans canvas when middle mouse button is dragged. no update to db
                if(ImGui::IsMouseDragging(ImGuiMouseButton_Middle)){
                    ImVec2 delta= ImGui::GetIO().MouseDelta;
                    cached_devices[i].pos_x +=delta.x;
                    cached_devices[i].pos_y +=delta.y;

                }
                if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
                    activeDevNodeID = int(cached_devices[i].id);
                    drag_mode = dragMode::move;
                    ImVec2 delta = ImGui::GetIO().MouseDelta;
                    cached_devices[i].pos_x += delta.x;
                    cached_devices[i].pos_y += delta.y;
                }
                if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)&& activeDevNodeID != -1) {
                    drag_mode = dragMode::none;
                    //temp fix for id autoincrement in db
                    if(activeDevNodeID> cached_devices.size()){
                        db_manager.updateDevice(cached_devices[cached_devices.size()-1]);
                    }
                    else{
                        db_manager.updateDevice(cached_devices[activeDevNodeID-1]);
                    }

                    activeDevNodeID = -1;
                }

                bool isSelected = (activeDevNodeID == cached_devices[i].id);
                ImU32 devBgColor, devBorderColor;
                if (isSelected) {
                    devBgColor = IM_COL32(65, 70, 85, 255);
                    devBorderColor = IM_COL32(100, 180, 255, 255);
                }
                else {
                    devBgColor = IM_COL32(50, 52, 60, 255);
                    devBorderColor = IM_COL32(100, 100, 110, 255);
                }

                canvDrawList->AddRectFilled(devNodeMin, devNodeMax, devBgColor, 6.0f);
                canvDrawList->AddRect(devNodeMin, devNodeMax, devBorderColor, 6.0f, 0, 1.5f);

                ImGui::SetCursorScreenPos(ImVec2(devNodeMin.x + devPadding, devNodeMin.y + devPadding));
                ImGui::PushTextWrapPos(ImGui::GetCursorPos().x + textWidth);
                ImGui::TextUnformatted(cached_devices[i].name.c_str());
                ImGui::PopTextWrapPos();

                canvDrawList->AddTriangleFilled(
                    ImVec2(devNodeMax.x - 2.0f, devNodeMax.y - 2.0f),
                    ImVec2(devNodeMax.x - resizeHandleSize, devNodeMax.y - 2.0f),
                    ImVec2(devNodeMax.x - 2.0f, devNodeMax.y - resizeHandleSize),
                    IM_COL32(180, 180, 190, 200)
                );
                ImGui::PopID();
            }
            canvDrawList->PopClipRect();

        
        }
        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("Devices")) {
                if (ImGui::MenuItem("Add Device")) {
                    Device newDevice;
                    if (cached_devices.empty()) {
                        newDevice.id = 1;
                    }
                    else {
                        newDevice.id = cached_devices.size() + 1;
                    }
                    //new name upon creation
                    newDevice.name = "New Device" + to_string(newDevice.id);
                    newDevice.pos_x = canvWindSize.x / 2.0f;
                    newDevice.pos_y = canvWindSize.y / 2.0f;
                    newDevice.comment = "";
                    //testing color
                    newDevice.hexColor = 0xFF0000;
                    cached_devices.push_back(newDevice);
                    //if device couldn't be added to database roll back. 
                    if (!db_manager.insertDevice(newDevice)) {
                        cached_devices.pop_back();
                        current_error = db_manager.getLastError();
                        ImGui::OpenPopup(current_error.getCodeID().c_str());
                    }
                }
                if (ImGui::BeginMenu("Remove Device", !cached_devices.empty())) {
                    int selected_device_idx = -1;
                    for (int i = 0; i < static_cast<int>(cached_devices.size()); i++) {
                        ImGui::PushID(cached_devices[i].id);
                        string deviceLabel = cached_devices[i].name + " (ID: " + std::to_string(cached_devices[i].id) + ")";
                        if (ImGui::MenuItem(deviceLabel.c_str())) {
                            selected_device_idx = i;
                        }
                        ImGui::PopID();
                    }
                    if (selected_device_idx != -1) {
                        if (db_manager.deleteDevice(cached_devices[selected_device_idx].id)) {
                            cached_devices.erase(cached_devices.begin() + selected_device_idx);
                        }
                        else {
                            current_error = db_manager.getLastError();;
                            ImGui::OpenPopup(current_error.getCodeID().c_str());
                        }

                    }

                    if (selected_device_idx >= static_cast<int>(cached_devices.size())) {
                        selected_device_idx = static_cast<int>(cached_devices.size()) - 1;
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Busses")) {
                if (ImGui::MenuItem("Add Bus")) {
                    Bus newBus;
                    if (cached_buses.empty()) {
                        newBus.id = 1;
                    }
                    else {
                        newBus.id = cached_buses.size() + 1;
                    }
                    //new name upon creation
                    newBus.name = "New Bus" + to_string(newBus.id);
                    newBus.nominal_bit_rate = 500000;
                    if (db_manager.insertBus(newBus)) {
                        cached_buses.push_back(newBus);
                    }
                    else {
                        current_error = db_manager.getLastError();
                        ImGui::OpenPopup(current_error.getCodeID().c_str());
                    }
                }
                if (ImGui::BeginMenu("Remove Bus", !cached_buses.empty())) {
                    int selected_bus_idx = -1;
                    for (int i = 0; i < static_cast<int>(cached_buses.size()); i++) {
                        ImGui::PushID(cached_buses[i].id);
                        string busLabel = cached_buses[i].name + " (ID: " + std::to_string(cached_buses[i].id) + ")";
                        if (ImGui::MenuItem(busLabel.c_str())) {
                            selected_bus_idx = i;
                        }
                        ImGui::PopID();
                    }
                    if (selected_bus_idx != -1) {
                        if (db_manager.deleteBus(cached_buses[selected_bus_idx].id)) {
                            cached_buses.erase(cached_buses.begin() + selected_bus_idx);
                        }
                        else {
                            current_error = db_manager.getLastError();
                            ImGui::OpenPopup(current_error.getCodeID().c_str());
                        }

                    }

                    if (selected_bus_idx >= static_cast<int>(cached_buses.size())) {
                        selected_bus_idx = static_cast<int>(cached_buses.size()) - 1;
                    }
                    ImGui::EndMenu();

                }
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }
        ImGui::End();
    }
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    //ImGui::Begin("Program Workspace");
    //ImVec2 dockedWindowSize = ImGui::GetContentRegionAvail();

    //ImGui::SetNextWindowSize(ImVec2(1050, 200), ImGuiCond_FirstUseEver);
    //ImGui::SetCursorPos(ImVec2(dockedWindowSize.x / 6, dockedWindowSize.y / 4));

    if (loadButtonPressed) {
        ImGui::BeginDisabled(fileOpened);
        selectedDBPath = getDBFilePath();
        validFile = !selectedDBPathVaild(selectedDBPath, current_error);
        if (!validFile) {
            selectedDBPath = nullopt;
            ImGui::OpenPopup(current_error.getCodeID().c_str());
        }
        loadButtonPressed = false;
        ImGui::EndDisabled();
    }

    //if (fileOpened) {
    //    //ImGui::SameLine();
    //    if (ImGui::Button("Close Database")) {
    //        db_manager.closeDatabase();
    //        fileOpened = false;
    //        selectedDBPath = nullopt;
    //        loaded_db_path.clear();
    //        cached_devices.clear();
    //        cached_buses.clear();
    //        cached_messages.clear();
    //        cached_signals.clear();
    //        selected_device_idx = 0;
    //        signal_inspector_panel.resetSelection();
    //        validFile = false;
    //    }
    //}

    //ImGui::SetCursorPos(ImVec2(dockedWindowSize.x / 6 + 50.0f, (dockedWindowSize.y / 4) + 40.0f));
    if (validFile) {
        if (selectedDBPath->string() != loaded_db_path) {
            NetworkProject dummy_project;
            if (db_manager.loadProject(selectedDBPath->string(), dummy_project)) {
                loaded_db_path = selectedDBPath->string();
                fileOpened = true;
                cached_devices = db_manager.getDevices();
                cached_buses = db_manager.getBuses();
                cached_messages = db_manager.getMessages();
                cached_signals = db_manager.getSignals();
                selected_device_idx = 0;
            }
            else {
                current_error = db_manager.getLastError();
                ImGui::OpenPopup(current_error.getCodeID().c_str());
                selectedDBPath = std::nullopt;
                validFile = false;
                fileOpened = false;
            }
        }

        if (fileOpened) {
            //ImGui::Text("Selected Database:");
            //ImGui::TextWrapped("%s", selectedDBPath->filename().string().c_str());

            if (!cached_devices.empty()) {
                if (selected_device_idx < 0 || selected_device_idx >= static_cast<int>(cached_devices.size())) {
                    selected_device_idx = 0;
                }

                //if (cached_devices.size() > 1) {
                //    ImGui::SetCursorPos(ImVec2(dockedWindowSize.x / 6, dockedWindowSize.y / 2 - 40.0f));
                //    if (ImGui::Button("< Prev") && selected_device_idx > 0) {
                //        selected_device_idx--;
                //    }
                //    ImGui::SameLine();
                //    ImGui::Text("Device %d of %zu", selected_device_idx + 1, cached_devices.size());
                //    ImGui::SameLine();
                //    if (ImGui::Button("Next >") && selected_device_idx + 1 < static_cast<int>(cached_devices.size())) {
                //        selected_device_idx++;
                //    }
                //}

                const auto& current_dev = cached_devices[selected_device_idx];

                std::string bus_ids_str;
                if (current_dev.connected_bus_ids.empty()) {
                    bus_ids_str = "None";
                }
                else {
                    for (size_t b = 0; b < current_dev.connected_bus_ids.size(); ++b) {
                        if (b > 0) bus_ids_str += ", ";
                        bus_ids_str += std::to_string(current_dev.connected_bus_ids[b]);
                    }
                }

                //for (int i = 0; i < 5; i++) {
                //    ImGui::SetCursorPos(ImVec2(dockedWindowSize.x / 6, dockedWindowSize.y / 2 + (i * 40)));
                //    switch (i) {
                //    case 0:
                //        ImGui::Text("Device ID: %lld", static_cast<long long>(current_dev.id));
                //        break;
                //    case 1:
                //        ImGui::Text("Device Name: %s", current_dev.name.c_str());
                //        break;
                //    case 2:
                //        ImGui::Text("Position: (%.1f, %.1f)", current_dev.pos_x, current_dev.pos_y);
                //        break;
                //    case 3:
                //        ImGui::Text("Comment: %s", current_dev.comment.empty() ? "(none)" : current_dev.comment.c_str());
                //        break;
                //    case 4:
                //        ImGui::Text("Connected Bus IDs: %s", bus_ids_str.c_str());
                //        break;
                //    }
                //}
            }
            //else {
            //    ImGui::SetCursorPos(ImVec2(dockedWindowSize.x / 6, dockedWindowSize.y / 2));
            //    ImGui::Text("No devices found in this database.");
            //}
        }
    }
    //else {
    //    ImGui::Text("No database file selected.");
    //}

    DrawErrorPopup(current_error.getCodeID(), current_error.getMessage());
    //ImGui::End();

    if (fileOpened) {
        //renderDatabaseInspector();
    }
    if (show_signal_editor) {
        if (signal_inspector_panel.render(db_manager, &show_signal_editor)) {
            refreshCache();
        }
    }
    if (show_network_editor) {
        if (network_editor_panel.render(db_manager, &show_network_editor)) {
            refreshCache();
        }
    }
}

void UserInterface::refreshCache() {
    if (!db_manager.isOpen()) return;
    cached_devices = db_manager.getDevices();
    cached_buses = db_manager.getBuses();
    cached_messages = db_manager.getMessages();
    cached_signals = db_manager.getSignals();
}

void UserInterface::renderDatabaseInspector() {
    ImGui::Begin("Database Inspector");

    if (ImGui::BeginTabBar("DatabaseTabs")) {
        // Tab 1: Devices
        if (ImGui::BeginTabItem("Devices")) {
            ImGui::Text("Total Devices: %zu", cached_devices.size());
            if (ImGui::BeginTable("DevicesTable", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable)) {
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40.0f);
                ImGui::TableSetupColumn("Name");
                ImGui::TableSetupColumn("Position");
                ImGui::TableSetupColumn("Connected Buses");
                ImGui::TableSetupColumn("Comment");
                ImGui::TableHeadersRow();

                for (size_t i = 0; i < cached_devices.size(); ++i) {
                    const auto& dev = cached_devices[i];
                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    if (ImGui::Selectable(std::to_string(dev.id).c_str(), selected_device_idx == static_cast<int>(i), ImGuiSelectableFlags_SpanAllColumns)) {
                        selected_device_idx = static_cast<int>(i);
                    }

                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%s", dev.name.c_str());

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("(%.1f, %.1f)", dev.pos_x, dev.pos_y);

                    ImGui::TableSetColumnIndex(3);
                    std::string buses;
                    for (size_t b = 0; b < dev.connected_bus_ids.size(); ++b) {
                        if (b > 0) buses += ", ";
                        buses += std::to_string(dev.connected_bus_ids[b]);
                    }
                    ImGui::Text("%s", buses.empty() ? "-" : buses.c_str());

                    ImGui::TableSetColumnIndex(4);
                    ImGui::Text("%s", dev.comment.c_str());
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }

        // Tab 2: Buses
        if (ImGui::BeginTabItem("Buses")) {
            ImGui::Text("Total Buses: %zu", cached_buses.size());
            if (ImGui::BeginTable("BusesTable", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable)) {
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40.0f);
                ImGui::TableSetupColumn("Name");
                ImGui::TableSetupColumn("Nominal Rate");
                ImGui::TableSetupColumn("Type");
                ImGui::TableSetupColumn("Color");
                ImGui::TableSetupColumn("Comment");
                ImGui::TableHeadersRow();

                for (const auto& bus : cached_buses) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%lld", static_cast<long long>(bus.id));

                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%s", bus.name.c_str());

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%d bps", bus.nominal_bit_rate);

                    ImGui::TableSetColumnIndex(3);
                    ImGui::Text("%s", bus.is_fd ? "CAN FD" : "Standard CAN");

                    ImGui::TableSetColumnIndex(4);
                    ImGui::Text("0x%06X", bus.color);

                    ImGui::TableSetColumnIndex(5);
                    ImGui::Text("%s", bus.comment.c_str());
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }

        // Tab 3: Messages
        if (ImGui::BeginTabItem("Messages")) {
            ImGui::Text("Total Messages: %zu", cached_messages.size());
            if (ImGui::BeginTable("MessagesTable", 8, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable)) {
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40.0f);
                ImGui::TableSetupColumn("Name");
                ImGui::TableSetupColumn("CAN ID");
                ImGui::TableSetupColumn("Bus ID");
                ImGui::TableSetupColumn("Transmitter");
                ImGui::TableSetupColumn("Type");
                ImGui::TableSetupColumn("DLC");
                ImGui::TableSetupColumn("Cycle (ms)");
                ImGui::TableHeadersRow();

                for (const auto& msg : cached_messages) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%lld", static_cast<long long>(msg.id));

                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%s", msg.name.c_str());

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("0x%X (%u)", msg.can_id, msg.can_id);

                    ImGui::TableSetColumnIndex(3);
                    ImGui::Text("%lld", static_cast<long long>(msg.bus_id));

                    ImGui::TableSetColumnIndex(4);
                    if (msg.transmitter_id >= 0) {
                        ImGui::Text("%lld", static_cast<long long>(msg.transmitter_id));
                    }
                    else {
                        ImGui::Text("-");
                    }

                    ImGui::TableSetColumnIndex(5);
                    ImGui::Text("%s", msg.is_fd ? "FD" : (msg.is_extended ? "Ext" : "Std"));

                    ImGui::TableSetColumnIndex(6);
                    ImGui::Text("%d", msg.dlc);

                    ImGui::TableSetColumnIndex(7);
                    ImGui::Text("%d", msg.cycle_time_ms);
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }

        // Tab 4: Signals
        if (ImGui::BeginTabItem("Signals")) {
            ImGui::Text("Total Signals: %zu", cached_signals.size());
            if (ImGui::BeginTable("SignalsTable", 8, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable)) {
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40.0f);
                ImGui::TableSetupColumn("Message ID");
                ImGui::TableSetupColumn("Name");
                ImGui::TableSetupColumn("Start Bit");
                ImGui::TableSetupColumn("Length");
                ImGui::TableSetupColumn("Range");
                ImGui::TableSetupColumn("Unit");
                ImGui::TableSetupColumn("Comment");
                ImGui::TableHeadersRow();

                for (const auto& sig : cached_signals) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%lld", static_cast<long long>(sig.id));

                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%lld", static_cast<long long>(sig.message_id));

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%s", sig.name.c_str());

                    ImGui::TableSetColumnIndex(3);
                    ImGui::Text("%d", sig.start_bit);

                    ImGui::TableSetColumnIndex(4);
                    ImGui::Text("%d", sig.bit_length);

                    ImGui::TableSetColumnIndex(5);
                    ImGui::Text("[%.1f, %.1f]", sig.min_value, sig.max_value);

                    ImGui::TableSetColumnIndex(6);
                    ImGui::Text("%s", sig.unit.c_str());

                    ImGui::TableSetColumnIndex(7);
                    ImGui::Text("%s", sig.comment.c_str());
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();
}

void UserInterface::DrawErrorPopup(string popup_id, string error_message) {
    ImGui::SetNextWindowSize(ImVec2(300, 0));
    if (ImGui::BeginPopupModal(popup_id.c_str(), NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("%s", error_message.c_str());
        ImGui::Separator();
        ImGui::SetCursorPosX(ImGui::GetWindowSize().x - 85);
        if (ImGui::Button("OK", ImVec2(75, 0))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

//no implementation of movable devices yet
void UserInterface::deviceUI() {

}

UserInterface::~UserInterface() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}
