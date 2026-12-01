#include "editor.hpp"

#include "core/readable_files/project_file_handler.hpp"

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
#include "core/input/input_system.hpp"
#include "core/readable_files/voxelfox_file_handler.hpp"
#include "core/scripting/lua_script.hpp"
#include "core/util/util.hpp"

namespace {
    void reportSaveError(const std::exception &error) {
        Util::Log::error(std::format("Failed to save project: {}", error.what()));
        tinyfd_messageBox("Save Project Failed", error.what(), "ok", "error", 1);
    }

    void reportPlaytestError(const std::exception &error) {
        const std::string message = std::format("Failed to start Playtest: {}", error.what());
        Util::Log::error(message);
        tinyfd_messageBox("Playtest Failed", message.c_str(), "ok", "error", 1);
    }

    std::wstring quoteWindowsArgument(const std::wstring_view argument) {
        std::wstring quoted = L"\"";
        std::size_t backslashes = 0;
        for (const wchar_t character: argument) {
            if (character == L'\\') {
                ++backslashes;
                continue;
            }

            if (character == L'"') {
                quoted.append(backslashes * 2 + 1, L'\\');
                quoted.push_back(L'"');
            } else {
                quoted.append(backslashes, L'\\');
                quoted.push_back(character);
            }
            backslashes = 0;
        }

        quoted.append(backslashes * 2, L'\\');
        quoted.push_back(L'"');
        return quoted;
    }

    void launchPlaytest(const std::filesystem::path &projectPath) {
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

        STARTUPINFOW startupInfo{};
        startupInfo.cb = static_cast<DWORD>(sizeof(startupInfo));
        PROCESS_INFORMATION processInfo{};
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

    bool inputString(const char *label, std::string &value) {
        std::vector<char> buffer(value.size() + 4096, '\0');
        value.copy(buffer.data(), value.size());

        if (!ImGui::InputText(label, buffer.data(), buffer.size())) {
            return false;
        }

        value = buffer.data();
        return true;
    }

    template<typename T>
    void renderDropdown(
        const char *label,
        T &value,
        const std::vector<FieldValue> &options
    ) {
        auto getLabel = [](const T &v) -> std::string {
            if constexpr (std::is_same_v<T, std::string>)
                return v;
            else if constexpr (std::is_same_v<T, bool>)
                return v ? "True" : "False";
            else
                return std::format("{}", v);
        };

        const std::string preview = getLabel(value);

        if (!ImGui::BeginCombo(label, preview.c_str()))
            return;

        for (std::size_t i = 0; i < options.size(); ++i) {
            const T *option = std::get_if<T>(&options[i].value);

            if (!option)
                continue;

            ImGui::PushID(static_cast<int>(i));

            const bool selected = value == *option;
            const std::string optionLabel = getLabel(*option);

            if (ImGui::Selectable(optionLabel.c_str(), selected))
                value = *option;

            if (selected)
                ImGui::SetItemDefaultFocus();

            ImGui::PopID();
        }

        ImGui::EndCombo();
    }

    void renderField(SettingsDescriptor &descriptor) {
        ImGui::PushID(descriptor.s_displayName.c_str());
        std::visit([&](auto &value) -> void {
            using T = std::decay_t<decltype(value)>;

            const bool disabled = HasFlag(
                descriptor.s_flags, SettingsFlags::Disabled
            );

            const bool readOnly = HasFlag(
                descriptor.s_flags, SettingsFlags::ReadOnly
            );

            if (disabled)
                ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);

            if (readOnly)
                ImGui::PushItemFlag(ImGuiItemFlags_ReadOnly, true);

            if constexpr (
                std::is_same_v<T, int> ||
                std::is_same_v<T, double> ||
                std::is_same_v<T, bool>
            ) {
                if (!descriptor.s_options.empty()) {
                    renderDropdown("##value", value, descriptor.s_options);
                } else {
                    if constexpr (std::is_same_v<T, int>)
                        ImGui::InputInt("##value", &value);
                    else if constexpr (std::is_same_v<T, bool>)
                        ImGui::Checkbox("##value", &value);
                    else if constexpr (std::is_same_v<T, double>)
                        ImGui::InputDouble("##value", &value);
                }
            } else if constexpr (std::is_same_v<T, Vec3>) {
                double components[] = {value.x, value.y, value.z};
                if (ImGui::InputScalarN("##value", ImGuiDataType_Double, components, 3)) {
                    value.x = components[0];
                    value.y = components[1];
                    value.z = components[2];
                }
            } else if constexpr (std::is_same_v<T, std::string>) {
                if (!descriptor.s_options.empty()) {
                    renderDropdown("##value", value, descriptor.s_options);
                } else {
                    const bool multiline = HasFlag(
                        descriptor.s_flags, SettingsFlags::Multiline
                    );

                    const std::size_t extraCapacity = multiline ? 4096 : 256;

                    std::vector<char> buffer(
                        value.size() + extraCapacity, '\0'
                    );

                    value.copy(buffer.data(), value.size());

                    bool changed = false;

                    if (multiline) {
                        const ImVec2 available = ImGui::GetContentRegionAvail();

                        changed = ImGui::InputTextMultiline(
                            "##value",
                            buffer.data(),
                            buffer.size(),
                            ImVec2(
                                available.x,
                                ImGui::GetTextLineHeight() * 8
                            )
                        );
                    } else {
                        changed = ImGui::InputText(
                            "##value",
                            buffer.data(),
                            buffer.size()
                        );
                    }

                    if (changed)
                        value = buffer.data();
                }
            }

            if (disabled || readOnly)
                ImGui::PopItemFlag();
        }, descriptor.s_value.value);


        ImGui::PopID();
    }

    void applyProjectSettings(const ProjectFileEnvironment &env) {
        for (SettingsDescriptor *setting: ProjectSettings::getByPrefix("prs/")) {
            const auto sectionIt = env.find(setting->s_sectionName);
            if (sectionIt == env.end())
                continue;

            const auto valueIt = sectionIt->second.find(setting->s_displayName);
            if (valueIt == sectionIt->second.end())
                continue;

            if (valueIt->second.value.index() != setting->s_value.value.index()) {
                Util::Log::warning(std::format(
                    "Project setting \"{}\" in [{}] has a different type than its default; keeping the default",
                    setting->s_displayName,
                    setting->s_sectionName
                ));
                continue;
            }

            setting->s_value = valueIt->second;
        }
    }
}

Editor::Editor(
    SceneManager &sceneManager,
    Window &window,
    InputSystem &inputSystem,
    Camera &camera)
    : Environment({
        .sceneManager = sceneManager,
        .window = window,
        .inputSystem = inputSystem,
        .camera = camera,
        .uiRenderMode = UIRenderMode::Editor
    }) {
    inputSystem.setEditorDefaultBindings();

    m_editorScripts.emplace_back(
        std::make_unique<LuaScript>(m_luaEngine)
    );

    auto &script = *m_editorScripts.back();

    const auto success = script.setScript(
        "assets/scripts/camera_inputs.lua",
        {"editor"}
    );

    Util::Log::scriptLoadLog(success);

    m_luaEngine.addScript(&script);

    engineBus.subscribe<PrefixGroupSettingsChangedEvent>("prefix.settings.changed.prs/",
                                                         [this](const PrefixGroupSettingsChangedEvent &e) {
                                                             initializeProjectSettings();
                                                         });

    initializeProjectSettings();
}

void Editor::update(const float dt) {
    if (m_showProjectHub) {
        return;
    }

    m_luaEngine.runUpdate(dt);

    // Deleted cus editor doesn't need node scripts to be running
    // Environment::update(dt);
}

void Editor::initializeProjectSettings() {
    m_settingsGroups.clear();

    for (auto *setting: ProjectSettings::getByPrefix("prs/")) {
        m_settingsGroups[setting->s_sectionName].push_back(setting);
    }
}

void Editor::renderProjectSettingsWindow() {
    ImGui::SetNextWindowSize(ImVec2(600, 500));
    if (ImGui::Begin("Project Settings", &this->m_showProjectSettings,
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize)) {
        for (auto &[sectionName, settings]: m_settingsGroups) {
            if (!ImGui::CollapsingHeader(sectionName.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                continue;
            }

            const std::string tableId = sectionName + "Properties";
            if (ImGui::BeginTable(tableId.c_str(), 2,
                                  ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg
                                  | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_HighlightHoveredColumn)) {
                ImGui::TableSetupColumn("Property");
                ImGui::TableSetupColumn("Value");
                ImGui::TableHeadersRow();

                for (auto &settingsField: settings) {
                    ImGui::TableNextRow();

                    ImGui::TableNextColumn();
                    ImGui::Text("%s", settingsField->s_displayName.c_str());

                    ImGui::TableNextColumn();
                    renderField(
                        *settingsField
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
            const char *folder = tinyfd_selectFolderDialog(
                "Choose Project Parent Folder",
                m_projectHubFolder.c_str()
            );

            if (folder != nullptr) {
                m_projectHubFolder = folder;
                m_projectHubError.clear();
            }
        }

        if (!m_projectHubFolder.empty() && !m_projectHubName.empty()) {
            const std::filesystem::path preview =
                    std::filesystem::path(m_projectHubFolder) / m_projectHubName / "project.vfp";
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
            } catch (const std::exception &error) {
                m_projectHubError = error.what();
                Util::Log::error(std::format("Failed to create project: {}", error.what()));
            }
        }

        ImGui::SameLine();
        if (ImGui::Button("Open Existing Project", ImVec2(220.0f, 0.0f))) {
            const char *filters[] = {"*.vfp"};
            const char *path = tinyfd_openFileDialog(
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
                } catch (const std::exception &error) {
                    m_projectHubError = error.what();
                    Util::Log::error(std::format("Failed to open project: {}", error.what()));
                }
            }
        }

        ImGui::EndGroup();
    }

    ImGui::End();
}

void Editor::loadProject(const std::string &filePath) {
    ProjectFileHandler loaded{ProjectFile{.file = Util::File(filePath)}};
    loaded.load();

    applyProjectSettings(loaded.getEnv());

    m_projectFileHandler = std::move(loaded);
    m_activeProjectPath = filePath;
    initializeProjectSettings();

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
                    } catch (const std::exception &error) {
                        reportSaveError(error);
                    }
                }
            }

            if (ImGui::MenuItem("Playtest", nullptr, false, !m_activeProjectPath.empty())) {
                bool saved = false;
                try {
                    saveProject();
                    saved = true;
                } catch (const std::exception &error) {
                    reportSaveError(error);
                }

                if (saved) {
                    try {
                        launchPlaytest(m_activeProjectPath);
                    } catch (const std::exception &error) {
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

void Editor::saveProject() {
    if (m_activeProjectPath.empty()) {
        throw std::logic_error("Cannot save a project before choosing a project path");
    }

    ProjectFileEnvironment environment;
    for (const SettingsDescriptor *setting: ProjectSettings::getByPrefix("prs/")) {
        environment[setting->s_sectionName].insert_or_assign(
            setting->s_displayName,
            setting->s_value
        );
    }

    m_projectFileHandler = ProjectFileHandler{
        ProjectFile{
            .file = Util::File(m_activeProjectPath),
            .environment = std::move(environment)
        }
    };
    m_projectFileHandler.save();
}

void Editor::createProject(const std::filesystem::path &parentFolder, const std::string &projectName) {
    const std::filesystem::path projectFolder = parentFolder / projectName;
    const Util::Directory directory{projectFolder};

    m_activeProjectPath = directory.file("project.vfp").path();
    saveProject();
    initializeProjectSettings();
}
