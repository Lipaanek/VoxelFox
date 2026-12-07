#include "editor.hpp"

#include "core/file_system/project_file_handler.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <format>
#include <filesystem>
#include <functional>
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
#include "core/engine_settings.hpp"
#include "core/input/input_system.hpp"
#include "core/file_system/voxelfox_file_handler.hpp"
#include "core/resources/resource_directories.hpp"
#include "core/resources/resource_types/texture_resource.hpp"
#include "core/scripting/lua_script.hpp"
#include "core/util/util.hpp"

#include "nodes/light_3d.hpp"
#include "nodes/mesh_instance_3d.hpp"
#include "nodes/node3d.hpp"
#include "nodes/voxel_model.hpp"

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

    void launchPlaytest(const std::filesystem::path& projectRoot) {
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
        const std::filesystem::path absoluteProjectRoot = std::filesystem::absolute(projectRoot).lexically_normal();

        std::wstring commandLine = quoteWindowsArgument(executablePath.native());
        commandLine += L" --playback --project ";
        commandLine += quoteWindowsArgument(absoluteProjectRoot.native());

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

    std::vector<char>& getTextInputBuffer(
        std::unordered_map<std::string, std::vector<char>>& buffers,
        const std::string& key,
        const std::string& value,
        std::size_t extraCapacity
    ) {
        std::vector<char>& buffer = buffers[key];
        const std::size_t requiredSize = value.size() + extraCapacity + 1;
        if (buffer.size() != requiredSize) {
            buffer.assign(requiredSize, '\0');
        }

        if (value != buffer.data()) {
            std::fill(buffer.begin(), buffer.end(), '\0');
            value.copy(buffer.data(), value.size());
        }
        return buffer;
    }

    bool inputString(
        const char *label,
        std::string &value,
        std::unordered_map<std::string, std::vector<char>>& buffers,
        const std::string& key
    ) {
        std::vector<char>& buffer = getTextInputBuffer(
            buffers,
            key,
            value,
            4096
        );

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

    void renderField(
        SettingsDescriptor &descriptor,
        std::unordered_map<std::string, std::vector<char>>& textBuffers
    ) {
        if (HasFlag(descriptor.s_flags, SettingsFlags::Hidden))
            return;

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

                    std::vector<char>& buffer = getTextInputBuffer(
                        textBuffers,
                        descriptor.s_registryName,
                        value,
                        extraCapacity
                    );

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

            if (readOnly)
                ImGui::PopItemFlag();

            if (disabled)
                ImGui::PopItemFlag();
        }, descriptor.s_value.value);


        ImGui::PopID();
    }

    void renderSettingsWindow(
        const char* title,
        bool& showWindow,
        std::unordered_map<std::string, std::vector<SettingsDescriptor*>>& groups,
        std::unordered_map<std::string, std::vector<char>>& textBuffers,
        const std::function<void()>& save = {}
    ) {
        ImGui::SetNextWindowSize(ImVec2(600, 500));
        if (!ImGui::Begin(
            title,
            &showWindow,
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize
        )) {
            ImGui::End();
            return;
        }

        for (auto &[sectionName, settings]: groups) {
            if (!ImGui::CollapsingHeader(sectionName.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
                continue;

            const std::string tableId = sectionName + "Properties";
            if (!ImGui::BeginTable(
                tableId.c_str(),
                2,
                ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg
                    | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_HighlightHoveredColumn
            )) {
                continue;
            }

            ImGui::TableSetupColumn("Property");
            ImGui::TableSetupColumn("Value");
            ImGui::TableHeadersRow();

            for (SettingsDescriptor* setting: settings) {
                if (HasFlag(setting->s_flags, SettingsFlags::Hidden))
                    continue;

                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%s", setting->s_displayName.c_str());
                ImGui::TableNextColumn();
                renderField(*setting, textBuffers);
            }

            ImGui::EndTable();
        }

        if (save)
            if (ImGui::Button("Save Settings"))
                save();

        ImGui::End();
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

    void validateProjectCreation(
        const std::filesystem::path& parentFolder,
        const std::string& projectName
    ) {
        const std::filesystem::path projectFolder(projectName);
        if (parentFolder.empty() || !std::filesystem::is_directory(parentFolder))
            throw std::invalid_argument("Choose an existing parent folder.");
        if (
            projectName.find_first_not_of(" \t\r\n") == std::string::npos
            || projectFolder == "."
            || projectFolder == ".."
            || projectFolder.has_parent_path()
            || projectFolder.has_root_name()
            || projectFolder.has_root_directory()
        ) {
            throw std::invalid_argument("Enter a project name without path separators.");
        }
        if (std::filesystem::exists(parentFolder / projectFolder))
            throw std::runtime_error("A folder with that project name already exists.");
    }

    std::string getIconTexturePath(std::string_view iconName) {
        return std::format("assets/icons/{}.png", iconName);
    }

    std::shared_ptr<TextureResource> getIconTexture(
        ResourceManager& resourceManager,
        std::unordered_map<std::string, ResourceID>& textureIDs,
        const std::string& path
    ) {
        const auto cachedID = textureIDs.find(path);
        if (cachedID != textureIDs.end()) {
            if (const auto texture = resourceManager.getResource<TextureResource>(cachedID->second))
                return texture;

            textureIDs.erase(cachedID);
        }

        TextureResourceLoadInfo loadInfo;
        loadInfo.s_resourcePath = path;
        const auto texture = resourceManager.load<TextureResource>(loadInfo);
        if (!texture)
            return {};

        textureIDs.emplace(path, texture->getID());
        return texture;
    }

    GLuint getSceneTreeNodeTexture(
        Node* node,
        ResourceManager& resourceManager,
        std::unordered_map<std::string, ResourceID>& textureIDs,
        std::unordered_map<std::string, unsigned int>& textureCache
    ) {
        std::string_view iconName = "node";
        if (typeid(*node) == typeid(MeshInstance3D))
            iconName = "mesh_instance3d";
        else if (typeid(*node) == typeid(Light3D))
            iconName = "light3d";
        else if (typeid(*node) == typeid(VoxelModel))
            iconName = "voxel_model";
        else if (typeid(*node) == typeid(Node3D))
            iconName = "node3d";

        const std::string cacheKey(iconName);
        const auto cachedTexture = textureCache.find(cacheKey);
        if (cachedTexture != textureCache.end())
            return cachedTexture->second;

        const auto texture = getIconTexture(
            resourceManager,
            textureIDs,
            getIconTexturePath(iconName)
        );
        const GLuint textureID = texture ? texture->getTextureID() : 0;
        textureCache.emplace(cacheKey, textureID);
        return textureID;
    }

    GLuint getVisibilityTexture(
        ResourceManager& resourceManager,
        std::unordered_map<std::string, ResourceID>& textureIDs,
        std::unordered_map<std::string, unsigned int>& textureCache
    ) {
        static const std::string cacheKey = "visibility";
        const auto cachedTexture = textureCache.find(cacheKey);
        if (cachedTexture != textureCache.end())
            return cachedTexture->second;

        const auto texture = getIconTexture(
            resourceManager,
            textureIDs,
            getIconTexturePath("visibility")
        );
        const GLuint textureID = texture ? texture->getTextureID() : 0;
        textureCache.emplace(cacheKey, textureID);
        return textureID;
    }

    void renderSceneTreeMember(
        Node* node,
        Node*& selectedNode,
        ResourceManager& resourceManager,
        std::unordered_map<std::string, ResourceID>& textureIDs,
        std::unordered_map<std::string, unsigned int>& textureCache,
        const GLuint iconTexture,
        const bool defaultOpen = false
    ) {
        if (!node)
            return;

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;

        if (!node->hasChildren()) {
            flags |= ImGuiTreeNodeFlags_Leaf;
        }

        if (defaultOpen) {
            flags |= ImGuiTreeNodeFlags_DefaultOpen;
        }

        ImGui::PushID(node);
        const bool opened = ImGui::TreeNodeEx(
            "##tree",
            flags
        );

        ImGui::SameLine();

        constexpr float iconSize = 16.0f;
        constexpr float buttonSize = 20.0f;

        // Node icon
        ImGui::Image(iconTexture, ImVec2(iconSize, iconSize));

        if (ImGui::IsItemClicked()) {
            selectedNode = node;
        }

        ImGui::SameLine();

        // Reserve space for the visibility button
        const float rightEdge = ImGui::GetWindowContentRegionMax().x;
        const float buttonX = rightEdge - buttonSize;

        const float textStartX = ImGui::GetCursorPosX();
        const float textWidth = buttonX - textStartX - 4.0f;

        // Node name
        const bool nodeClicked = ImGui::Selectable(
            node->getName().c_str(),
            node == selectedNode,
            ImGuiSelectableFlags_None,
            ImVec2(textWidth, buttonSize)
        );
        if (nodeClicked || ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            selectedNode = node;
        }

        if (ImGui::BeginPopupContextItem("##nodeContextMenu", ImGuiPopupFlags_MouseButtonRight)) {
            if (ImGui::MenuItem("Delete")) {}
            if (ImGui::MenuItem("Rename")) {}
            if (ImGui::MenuItem("Add Child Node")) {}

            ImGui::EndPopup();
        }

        // Visibility button
        ImGui::SameLine();
        ImGui::SetCursorPosX(buttonX);

        ImGui::InvisibleButton(
            "##visibility",
            ImVec2(buttonSize, buttonSize)
        );

        if (ImGui::IsItemClicked()) {
            node->setVisible(!node->isVisible());
        }

        const ImVec2 buttonMin = ImGui::GetItemRectMin();
        const ImVec2 buttonMax = ImGui::GetItemRectMax();

        const ImU32 tint = node->isVisible()
            ? IM_COL32(255, 255, 255, 255)
            : IM_COL32(255, 255, 255, 80);

        ImGui::GetWindowDrawList()->AddImage(
            static_cast<ImTextureID>(static_cast<intptr_t>(
                getVisibilityTexture(resourceManager, textureIDs, textureCache)
            )),
            buttonMin,
            buttonMax,
            ImVec2(0, 0),
            ImVec2(1, 1),
            tint
        );

        if (opened) {
            if (node->hasChildren()) {
                for (const auto& child : node->getChildren()) {
                    renderSceneTreeMember(
                        child.get(),
                        selectedNode,
                        resourceManager,
                        textureIDs,
                        textureCache,
                        getSceneTreeNodeTexture(child.get(), resourceManager, textureIDs, textureCache)
                    );
                }
            }

            ImGui::TreePop();
        }
        ImGui::PopID();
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

    this->m_editorScripts.emplace_back(
        std::make_unique<LuaScript>(this->m_luaEngine)
    );

    auto &script = *this->m_editorScripts.back();

    const auto success = script.setScript(
        "assets/scripts/camera_inputs.lua",
        {"editor"}
    );

    Util::Log::scriptLoadLog(success);

    this->m_luaEngine.addScript(&script);

    engineBus.subscribe<PrefixGroupSettingsChangedEvent>("p_prefix.settings.changed.prs/",
        [this](const PrefixGroupSettingsChangedEvent &) {
            initializeProjectSettings();
    });

    engineBus.subscribe<PrefixGroupSettingsChangedEvent>("e_prefix.settings.changed.eng/",
        [this](const PrefixGroupSettingsChangedEvent &) {
            initializeEngineSettings();
    });

    initializeProjectSettings();
    initializeEngineSettings();
}

void Editor::update(const float dt) {
    if (this->m_showProjectHub) {
        return;
    }

    this->m_luaEngine.runUpdate(dt);

    // Deleted cus editor doesn't need node scripts to be running
    // Environment::update(dt);
}

void Editor::initializeProjectSettings() {
    m_projectSettingsGroups.clear();

    for (auto *setting: ProjectSettings::getByPrefix("prs/")) {
        this->m_projectSettingsGroups[setting->s_sectionName].push_back(setting);
    }
}

void Editor::initializeEngineSettings() {
    this->m_engineSettingsGroups.clear();

    for (auto *setting: EngineSettings::getByPrefix("eng/")) {
        this->m_engineSettingsGroups[setting->s_sectionName].push_back(setting);
    }
}

void Editor::renderSceneView() {
    const Scene* scene = m_sceneManager.getCurrentScene();
    if (!scene || !scene->getRoot()) {
        ImGui::TextDisabled("No scene loaded");
        return;
    }

    renderSceneTreeMember(
        scene->getRoot(),
        m_selectedNode,
        m_iconResourceManager,
        m_iconTextureIDs,
        m_iconTextureCache,
        getSceneTreeNodeTexture(
            scene->getRoot(),
            m_iconResourceManager,
            m_iconTextureIDs,
            m_iconTextureCache
        ),
        true
    );

    if (ImGui::BeginPopupContextWindow(
            "##sceneContextMenu",
            ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems
        )) {
        if (ImGui::MenuItem("Create Node")) {}

        ImGui::EndPopup();
    }
}

void Editor::renderProjectSettingsWindow() {
    renderSettingsWindow(
        "Project Settings",
        this->m_showProjectSettings,
        this->m_projectSettingsGroups,
        this->m_textInputBuffers
    );
}

void Editor::renderEngineSettingsWindow() {
    renderSettingsWindow(
        "Engine Settings",
        this->m_showEngineSettings,
        this->m_engineSettingsGroups,
        this->m_textInputBuffers,
        [this]() { this->saveEngineSettings(); }
    );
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
        if (inputString(
            "Project name",
            this->m_projectHubName,
            this->m_textInputBuffers,
            "projectHub.projectName"
        )) {
            this->m_projectHubError.clear();
        }

        ImGui::TextUnformatted("Parent folder");

        ImGui::SetNextItemWidth(hubWidth - browseButtonWidth - ImGui::GetStyle().ItemSpacing.x);

        if (inputString(
            "##projectFolder",
            this->m_projectHubFolder,
            this->m_textInputBuffers,
            "projectHub.projectFolder"
        )) {
            this->m_projectHubError.clear();
        }

        ImGui::SameLine();

        if (ImGui::Button("Browse...", ImVec2(browseButtonWidth, 0.0f))) {
            const char *folder = tinyfd_selectFolderDialog(
                "Choose Project Parent Folder",
                this->m_projectHubFolder.c_str()
            );

            if (folder != nullptr) {
                this->m_projectHubFolder = folder;
                this->m_projectHubError.clear();
            }
        }

        if (!this->m_projectHubFolder.empty() && !this->m_projectHubName.empty()) {
            const std::filesystem::path preview =
                    std::filesystem::path(this->m_projectHubFolder) / this->m_projectHubName / "project.vfp";
            ImGui::TextWrapped("Project file: %s", preview.string().c_str());
        }

        if (!this->m_projectHubError.empty()) {
            ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", this->m_projectHubError.c_str());
        }

        ImGui::Spacing();
        if (ImGui::Button("Create Project", ImVec2(220.0f, 0.0f))) {
            this->m_projectHubError.clear();
            try {
                const std::filesystem::path parentFolder(this->m_projectHubFolder);
                validateProjectCreation(parentFolder, this->m_projectHubName);
                createProject(parentFolder, this->m_projectHubName);
                this->m_showProjectHub = false;
            } catch (const std::exception &error) {
                this->m_projectHubError = error.what();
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
                    this->m_showProjectHub = false;
                    this->m_projectHubError.clear();
                } catch (const std::exception &error) {
                    this->m_projectHubError = error.what();
                    Util::Log::error(std::format("Failed to open project: {}", error.what()));
                }
            }
        }

        ImGui::EndGroup();
    }

    ImGui::End();
}

void Editor::loadProject(const std::string &filePath) {
    const std::filesystem::path projectFilePath = std::filesystem::absolute(filePath).lexically_normal();
    ProjectFileHandler loaded{ProjectFile{.file = Util::File(projectFilePath)}};
    loaded.load();

    const std::filesystem::path projectRoot = projectFilePath.parent_path();
    ResourceDirectories::getRawFolder(projectRoot);
    applyProjectSettings(loaded.getEnv());

    this->m_projectFileHandler = std::move(loaded);
    this->m_activeProjectPath = projectFilePath;
    this->m_activeProjectRoot = projectRoot;
    initializeProjectSettings();

    Util::Log::log(std::format("Loaded project: {}", this->m_activeProjectPath.string()));
}

void Editor::renderUi() {
    if (this->m_showProjectHub) {
        renderProjectHub();
        return;
    }

    if (this->m_showProjectSettings)
        this->renderProjectSettingsWindow();

    if (this->m_showEngineSettings)
        this->renderEngineSettingsWindow();

    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Save Project")) {
                if (m_activeProjectPath.empty()) {
                    this->m_showProjectHub = true;
                } else {
                    try {
                        saveProject();
                    } catch (const std::exception &error) {
                        reportSaveError(error);
                    }
                }
            }

            if (ImGui::MenuItem("Playtest", nullptr, false, !this->m_activeProjectPath.empty())) {
                bool saved = false;
                try {
                    saveProject();
                    saved = true;
                } catch (const std::exception &error) {
                    reportSaveError(error);
                }

                if (saved) {
                    try {
                        launchPlaytest(this->m_activeProjectRoot);
                    } catch (const std::exception &error) {
                        reportPlaytestError(error);
                    }
                }
            }

            if (ImGui::MenuItem("Project Hub")) {
                this->m_showProjectHub = true;
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Edit")) {
            if (ImGui::MenuItem("Project Settings")) {
                this->m_showProjectSettings = true;
            }

            if (ImGui::MenuItem("Engine Settings")) {
                this->m_showEngineSettings = true;
            }

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    const auto dockSpaceId = ImGui::GetID("Engine DockSpace");
    const auto* viewport = ImGui::GetMainViewport();

    if (ImGui::DockBuilderGetNode(dockSpaceId) == nullptr) {
        ImGui::DockBuilderAddNode(dockSpaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockSpaceId, viewport->Size);

        ImGuiID dockIdLeft = 0;
        ImGuiID dockIdMain = dockSpaceId;
        ImGui::DockBuilderSplitNode(dockIdMain, ImGuiDir_Left, 0.20f, &dockIdLeft, &dockIdMain);
        ImGuiID dockIdLeftTop = 0;
        ImGuiID dockIdLeftBottom = 0;
        ImGui::DockBuilderSplitNode(dockIdLeft, ImGuiDir_Up, 0.50f, &dockIdLeftTop, &dockIdLeftBottom);
        ImGui::DockBuilderDockWindow("Game", dockIdMain);
        ImGui::DockBuilderDockWindow("Scene", dockIdLeftTop);
        ImGui::DockBuilderDockWindow("Files", dockIdLeftBottom);
        ImGui::DockBuilderFinish(dockSpaceId);
    }

    this->m_uiRenderer.renderEditorDockSpace(dockSpaceId);

    if (ImGui::Begin("Scene")) {
        renderSceneView();
    }
    ImGui::End();

    ImGui::Begin("Files");
    ImGui::End();
}

void Editor::saveProject() {
    if (this->m_activeProjectPath.empty()) {
        throw std::logic_error("Cannot save a project before choosing a project path");
    }

    ProjectFileEnvironment environment;
    for (const SettingsDescriptor *setting: ProjectSettings::getByPrefix("prs/")) {
        environment[setting->s_sectionName].insert_or_assign(
            setting->s_displayName,
            setting->s_value
        );
    }

    this->m_projectFileHandler = ProjectFileHandler{
        ProjectFile{
            .file = Util::File(this->m_activeProjectPath),
            .environment = std::move(environment)
        }
    };
    this->m_projectFileHandler.save();
}

void Editor::saveEngineSettings() {
    ProjectFileEnvironment environment;
    for (const SettingsDescriptor *setting: EngineSettings::getByPrefix("eng/")) {
        environment[setting->s_sectionName].insert_or_assign(
            setting->s_displayName,
            setting->s_value
        );
    }

    engineFileHandler.setEnvironment(environment);

    engineFileHandler.save();
}

void Editor::createProject(const std::filesystem::path &parentFolder, const std::string &projectName) {
    const std::filesystem::path projectFolder =
        std::filesystem::absolute(parentFolder / projectName).lexically_normal();
    const Util::Directory directory{projectFolder};

    ResourceDirectories::getRawFolder(projectFolder);
    this->m_activeProjectPath = directory.file("project.vfp").path();
    this->m_activeProjectRoot = projectFolder;
    saveProject();
    initializeProjectSettings();
}
