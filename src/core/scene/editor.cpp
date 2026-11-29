#include "editor.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <format>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>
#include <string_view>

#include "imgui.h"
#include "imgui_internal.h"
#include "scene_manager.hpp"
#include "tinyfiledialogs.h"
#include "core/engine_config.hpp"
#include "core/input/input_system.hpp"
#include "core/readable_files/voxelfox_file_handler.hpp"
#include "core/scripting/lua_script.hpp"
#include "core/util/util.hpp"

namespace {
    void reportSaveError(const std::exception& error) {
        Util::Log::error(std::format("Failed to save project: {}", error.what()));
        tinyfd_messageBox("Save Project Failed", error.what(), "ok", "error", 1);
    }

    void reportPlaytestError(const std::exception& error) {
        const std::string message = std::format("Failed to start Playtest: {}", error.what());
        Util::Log::error(message);
        tinyfd_messageBox("Playtest Failed", message.c_str(), "ok", "error", 1);
    }

    std::wstring quoteWindowsArgument(const std::wstring_view argument) {
        std::wstring quoted = L"\"";
        std::size_t backslashes = 0;
        for (const wchar_t character : argument) {
            if (character == L'\\') {
                ++backslashes;
                continue;
            }

            if (character == L'"') {
                quoted.append(backslashes * 2 + 1, L'\\');
                quoted.push_back(L'"');
            }
            else {
                quoted.append(backslashes, L'\\');
                quoted.push_back(character);
            }
            backslashes = 0;
        }

        quoted.append(backslashes * 2, L'\\');
        quoted.push_back(L'"');
        return quoted;
    }

    void launchPlaytest(const std::filesystem::path& projectPath) {
        std::vector<wchar_t> executableBuffer(32768);
        const DWORD executableLength = GetModuleFileNameW(
            nullptr,
            executableBuffer.data(),
            static_cast<DWORD>(executableBuffer.size())
        );
        if (executableLength == 0) {
            throw std::system_error(
                static_cast<int>(GetLastError()),
                std::system_category(),
                "Could not determine the VoxelFox executable path"
            );
        }
        if (static_cast<std::size_t>(executableLength) >= executableBuffer.size()) {
            throw std::runtime_error("The VoxelFox executable path exceeds the supported length");
        }

        const std::filesystem::path executablePath(
            std::wstring(executableBuffer.data(), executableLength)
        );
        const std::filesystem::path absoluteProjectPath =
            std::filesystem::absolute(projectPath).lexically_normal();
        std::wstring commandLine = quoteWindowsArgument(executablePath.native());
        commandLine += L" --playback --project ";
        commandLine += quoteWindowsArgument(absoluteProjectPath.native());

        STARTUPINFOW startupInfo {};
        startupInfo.cb = static_cast<DWORD>(sizeof(startupInfo));
        PROCESS_INFORMATION processInfo {};
        if (!CreateProcessW(
            executablePath.c_str(),
            commandLine.data(),
            nullptr,
            nullptr,
            FALSE,
            0,
            nullptr,
            nullptr,
            &startupInfo,
            &processInfo
        )) {
            throw std::system_error(
                static_cast<int>(GetLastError()),
                std::system_category(),
                "Could not launch the Playtest process"
            );
        }

        CloseHandle(processInfo.hThread);
        CloseHandle(processInfo.hProcess);
    }

    bool inputString(const char* label, std::string& value) {
        std::vector<char> buffer(value.size() + 4096, '\0');
        value.copy(buffer.data(), value.size());

        if (!ImGui::InputText(label, buffer.data(), buffer.size())) {
            return false;
        }

        value = buffer.data();
        return true;
    }

    void setProjectName(ProjectSettings& settings, const std::string& projectName) {
        for (auto& group : settings.groups) {
            if (group.name != "Application") {
                continue;
            }

            for (auto& settingsField : group.fields) {
                if (settingsField.field.name == "Project Name") {
                    settingsField.field.fieldValue = FieldValue { .value = projectName };
                    return;
                }
            }
        }
    }

    void renderDropdown(
        const char* label,
        int& value,
        const std::vector<SettingsField::DropdownOption>& options
    ) {
        std::string preview = std::format("Unsupported ({})", value);
        for (const auto& option : options) {
            if (option.value == value) {
                preview = option.label;
                break;
            }
        }

        if (!ImGui::BeginCombo(label, preview.c_str())) {
            return;
        }

        for (std::size_t i = 0; i < options.size(); ++i) {
            const auto& option = options[i];
            ImGui::PushID(static_cast<int>(i));
            const bool selected = option.value == value;
            if (ImGui::Selectable(option.label.c_str(), selected)) {
                value = option.value;
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
            ImGui::PopID();
        }

        ImGui::EndCombo();
    }

    void renderField(
        const std::string& name,
        FieldValue& field,
        const bool multilineText = false,
        const std::vector<SettingsField::DropdownOption>* dropdownOptions = nullptr
    ) {
        ImGui::PushID(name.c_str());
        std::visit([&](auto& value) {
            using T = std::decay_t<decltype(value)>;

            if constexpr (std::is_same_v<T, int>) {
                if (dropdownOptions != nullptr && !dropdownOptions->empty()) {
                    renderDropdown("##value", value, *dropdownOptions);
                }
                else {
                    ImGui::InputInt("##value", &value);
                }
            }
            else if constexpr (std::is_same_v<T, bool>) {
                ImGui::Checkbox("##value", &value);
            }
            else if constexpr (std::is_same_v<T, double>) {
                ImGui::InputDouble("##value", &value);
            }
            else if constexpr (std::is_same_v<T, Vec3>) {
                double components[] = { value.x, value.y, value.z };
                if (ImGui::InputScalarN("##value", ImGuiDataType_Double, components, 3)) {
                    value.x = components[0];
                    value.y = components[1];
                    value.z = components[2];
                }
            }
            else if constexpr (std::is_same_v<T, std::string>) {
                const std::size_t extraCapacity = multilineText ? 4096 : 256;
                std::vector<char> buffer(value.size() + extraCapacity, '\0');
                value.copy(buffer.data(), value.size());

                bool changed = false;
                if (multilineText) {
                    const ImVec2 available = ImGui::GetContentRegionAvail();
                    changed = ImGui::InputTextMultiline(
                        "##value",
                        buffer.data(),
                        buffer.size(),
                        ImVec2(available.x, ImGui::GetTextLineHeight() * 8)
                    );
                }
                else {
                    changed = ImGui::InputText("##value", buffer.data(), buffer.size());
                }

                if (changed) {
                    value = buffer.data();
                }
            }
            else if constexpr (std::is_same_v<T, FieldValue::Array>) {
                if (ImGui::TreeNode("##array")) {
                    for (std::size_t i = 0; i < value.size(); ++i) {
                        renderField("[" + std::to_string(i) + "]", value[i]);
                    }

                    ImGui::TreePop();
                }
            }
        }, field.value);

        ImGui::PopID();
    }
}

Editor::Editor(
    SceneManager& sceneManager,
    Window& window,
    InputSystem& inputSystem,
    Camera& camera)
    : Environment({
        .sceneManager = sceneManager,
        .window = window,
        .inputSystem = inputSystem,
        .camera = camera,
        .uiRenderMode = UIRenderMode::Editor
    }),
    m_projectFile { .file = Util::File("project.vfp"), .environment = {}},
    m_projectFileHandler { m_projectFile }
{
    inputSystem.setEditorDefaultBindings();

    m_editorScripts.emplace_back(
        std::make_unique<LuaScript>(m_luaEngine)
    );

    auto& script = *m_editorScripts.back();

    const auto success = script.setScript(
        "assets/scripts/camera_inputs.lua",
        { "editor" }
    );

    Util::Log::scriptLoadLog(success);

    m_luaEngine.addScript(&script);
}

void Editor::update(const float dt) {
    if (m_showProjectHub) {
        return;
    }

    m_luaEngine.runUpdate(dt);

    // Deleted cus editor doesn't need node scripts to be running
    // Environment::update(dt);
}

ProjectFileHandler& Editor::getProjectFileHandler() noexcept {
    return m_projectFileHandler;
}

void Editor::renderProjectSettingsWindow() {
    ImGui::SetNextWindowSize(ImVec2(600, 500));
    if (ImGui::Begin("Project Settings", &this->m_showProjectSettings,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize)) {
        for (auto&[name, fields] : m_projectSettings.groups) {
            if (!ImGui::CollapsingHeader(name.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                continue;
            }

            const std::string tableId = name + "Properties";
            if (ImGui::BeginTable(tableId.c_str(), 2,
                ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg
                | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_HighlightHoveredColumn)) {

                ImGui::TableSetupColumn("Property");
                ImGui::TableSetupColumn("Value");
                ImGui::TableHeadersRow();

                for (auto& settingsField : fields) {
                    ImGui::TableNextRow();

                    ImGui::TableNextColumn();
                    ImGui::Text("%s", settingsField.field.name.c_str());

                    ImGui::TableNextColumn();
                    renderField(
                        settingsField.field.name,
                        settingsField.field.fieldValue,
                        settingsField.multilineText,
                        &settingsField.dropdownOptions
                    );
                }

                ImGui::EndTable();
            }
        }
    }

    ImGui::End();
}

void Editor::renderProjectHub() {
    const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(displaySize, ImGuiCond_Always);

    constexpr ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoDecoration
        | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoResize
        | ImGuiWindowFlags_NoScrollbar;

    if (ImGui::Begin("VoxelFox Project Hub", nullptr, flags)) {
        constexpr float hubHeight = 360.0f;
        constexpr float hubWidth = 640.0f;
        constexpr float browseButtonWidth = 110.0f;

        ImGui::SetCursorPos(ImVec2(
            (displaySize.x - hubWidth) * 0.5f,
            (displaySize.y - hubHeight) * 0.5f
        ));
        ImGui::BeginGroup();

        ImGui::TextUnformatted("VoxelFox Project Hub");
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::TextUnformatted("Create a project");

        ImGui::SetNextItemWidth(hubWidth);
        if (inputString("Project name", m_projectHubName)) {
            m_projectHubError.clear();
        }

        ImGui::TextUnformatted("Parent folder");

        ImGui::SetNextItemWidth(hubWidth - browseButtonWidth - ImGui::GetStyle().ItemSpacing.x);

        if (inputString("##projectFolder", m_projectHubFolder)) {
            m_projectHubError.clear();
        }

        ImGui::SameLine();

        if (ImGui::Button("Browse...", ImVec2(browseButtonWidth, 0.0f))) {
            const char* folder = tinyfd_selectFolderDialog(
                "Choose Project Parent Folder",
                m_projectHubFolder.c_str()
            );

            if (folder != nullptr) {
                m_projectHubFolder = folder;
                m_projectHubError.clear();
            }
        }

        if (!m_projectHubFolder.empty() && !m_projectHubName.empty()) {
            const std::filesystem::path preview = std::filesystem::path(m_projectHubFolder) / m_projectHubName / "project.vfp";
            ImGui::TextWrapped("Project file: %s", preview.string().c_str());
        }

        if (!m_projectHubError.empty()) {
            ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", m_projectHubError.c_str());
        }

        ImGui::Spacing();
        if (ImGui::Button("Create Project", ImVec2(220.0f, 0.0f))) {
            m_projectHubError.clear();
            try {
                const std::filesystem::path parentFolder(m_projectHubFolder);
                const std::filesystem::path projectName(m_projectHubName);
                if (parentFolder.empty() || !std::filesystem::is_directory(parentFolder)) {
                    throw std::invalid_argument("Choose an existing parent folder.");
                }
                if (m_projectHubName.find_first_not_of(" \t\r\n") == std::string::npos
                    || projectName == "."
                    || projectName == ".."
                    || projectName.has_parent_path()
                    || projectName.has_root_name()
                    || projectName.has_root_directory()) {
                    throw std::invalid_argument("Enter a project name without path separators.");
                }
                if (std::filesystem::exists(parentFolder / projectName)) {
                    throw std::runtime_error("A folder with that project name already exists.");
                }

                createProject(parentFolder, m_projectHubName);
                m_showProjectHub = false;
            }
            catch (const std::exception& error) {
                m_projectHubError = error.what();
                Util::Log::error(std::format("Failed to create project: {}", error.what()));
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("Open Existing Project", ImVec2(220.0f, 0.0f))) {
            const char* filters[] = { "*.vfp" };
            const char* path = tinyfd_openFileDialog(
                "Open VoxelFox Project",
                "",
                1,
                filters,
                "VoxelFox project",
                0
            );
            if (path != nullptr) {
                try {
                    loadProject(path);
                    m_showProjectHub = false;
                    m_projectHubError.clear();
                }
                catch (const std::exception& error) {
                    m_projectHubError = error.what();
                    Util::Log::error(std::format("Failed to open project: {}", error.what()));
                }
            }
        }

        ImGui::EndGroup();
    }

    ImGui::End();
}

void Editor::loadProject(const std::string& filePath) {
    m_projectFileHandler.load(filePath);
    readProjectSettings(m_projectFile, m_projectSettings);
    m_activeProjectPath = filePath;

    Util::Log::log(std::format("Loaded project: {}", m_activeProjectPath.string()));
}

void Editor::renderEditorUI() {
    if (m_showProjectHub) {
        renderProjectHub();
        return;
    }

    if (this->m_showProjectSettings)
        this->renderProjectSettingsWindow();

    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Save Project")) {
                if (m_activeProjectPath.empty()) {
                    m_showProjectHub = true;
                } else {
                    try {
                        saveProject();
                    } catch (const std::exception& error) {
                        reportSaveError(error);
                    }
                }
            }

            if (ImGui::MenuItem("Playtest", nullptr, false, !m_activeProjectPath.empty())) {
                bool saved = false;
                try {
                    saveProject();
                    saved = true;
                }
                catch (const std::exception& error) {
                    reportSaveError(error);
                }

                if (saved) {
                    try {
                        launchPlaytest(m_activeProjectPath);
                    }
                    catch (const std::exception& error) {
                        reportPlaytestError(error);
                    }
                }
            }

            if (ImGui::MenuItem("Project Hub")) {
                m_showProjectHub = true;
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Edit")) {
            if (ImGui::MenuItem("Project Settings")) {
                this->m_showProjectSettings = true;
            }

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    m_uiRenderer.renderEditorDockspace();
}

void Editor::saveProject() const {
    if (m_activeProjectPath.empty()) {
        throw std::logic_error("Cannot save a project before choosing a project path");
    }

    writeProjectSettings(m_projectFileHandler, m_projectSettings);
    m_projectFileHandler.save();
}

void Editor::createProject(const std::filesystem::path& parentFolder, const std::string& projectName) {
    const std::filesystem::path projectFolder = parentFolder / projectName;
    const Util::Directory directory { projectFolder };
    ProjectSettings pendingSettings = m_projectSettings;
    setProjectName(pendingSettings, projectName);

    ProjectFile pendingProject {
        .file = directory.file("project.vfp"),
        .environment = {}
    };

    const ProjectFileHandler pendingHandler { pendingProject };
    writeProjectSettings(pendingHandler, pendingSettings);
    pendingHandler.save();

    m_projectFile = std::move(pendingProject);
    m_projectSettings = std::move(pendingSettings);
    m_activeProjectPath = projectFolder / "project.vfp";
}

void Editor::saveProjectAs(const std::string& filePath) {
    const std::filesystem::path selectedPath { filePath };
    const std::string projectName = selectedPath.stem().string();

    if (projectName.empty()) {
        Util::Log::error("Project name cannot be empty");
        return;
    }

    const std::filesystem::path projectFolder = selectedPath.parent_path() / projectName;
    const Util::Directory directory { projectFolder };

    ProjectFile pendingProject = m_projectFile;
    pendingProject.file = directory.file("project.vfp");
    ProjectSettings pendingSettings = m_projectSettings;
    setProjectName(pendingSettings, projectName);

    const ProjectFileHandler pendingHandler { pendingProject };
    pendingHandler.addSection("application");
    pendingHandler.addVariable(
        "application",
        "version",
        FieldValue { .value = std::string{ EngineConfig::ENGINE_VERSION } }
    );

    pendingHandler.addVariable(
        "application",
        "project_name",
        FieldValue { .value = projectName }
    );
    writeProjectSettings(pendingHandler, pendingSettings);
    pendingHandler.save();

    m_projectFile = std::move(pendingProject);
    m_projectSettings = std::move(pendingSettings);
    m_activeProjectPath = projectFolder / "project.vfp";
}
