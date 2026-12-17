#include "editor.hpp"

#include "core/file_system/project_file_handler.hpp"
#include "platform/playtest_launcher.hpp"
#include "core/editor_ui/tree_view.hpp"

#include <algorithm>
#include <cstdint>
#include <format>
#include <filesystem>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>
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
#include "core/resources/resource_saver.hpp"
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

        std::vector<char> &getTextInputBuffer(
                std::unordered_map<std::string, std::vector<char> > &buffers,
                const std::string &key,
                const std::string &value,
                const std::size_t extraCapacity
        ) {
                std::vector<char> &buffer = buffers[key];
                const std::size_t minimumSize = value.size() + 1;
                if (buffer.size() < minimumSize) {
                        const std::size_t requestedSize = minimumSize + extraCapacity;
                        const std::size_t grownSize = buffer.empty()
                                                              ? requestedSize
                                                              : buffer.size() * 2;
                        buffer.resize(std::max(requestedSize, grownSize), '\0');
                }

                if (value != buffer.data()) {
                        std::ranges::fill(buffer, '\0');
                        value.copy(buffer.data(), value.size());
                }
                return buffer;
        }

        bool inputString(const char *label, std::string &value,
                         std::unordered_map<std::string, std::vector<char> > &buffers, const std::string &key) {
                std::vector<char> &buffer = getTextInputBuffer(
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
        void renderDropdown(const char *label, T &value, const std::vector<FieldValue> &options) {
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
                std::unordered_map<std::string, std::vector<char> > &textBuffers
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

                                        std::vector<char> &buffer = getTextInputBuffer(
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
                const char *title,
                bool &showWindow,
                std::unordered_map<std::string, std::vector<SettingsDescriptor *> > &groups,
                std::unordered_map<std::string, std::vector<char> > &textBuffers,
                const std::function<void()> &save = {}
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

                        for (SettingsDescriptor *setting: settings) {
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
                const std::filesystem::path &parentFolder,
                const std::string &projectName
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

        GLuint getIconTexture(
                const std::string_view iconName,
                ResourceManager &resourceManager,
                std::unordered_map<std::string, ResourceID> &textureIDs,
                std::unordered_map<std::string, unsigned int> &textureCache
        ) {
                const std::string cacheKey(iconName);
                if (const auto cachedTexture = textureCache.find(cacheKey); cachedTexture != textureCache.end())
                        return cachedTexture->second;

                const std::string path = std::format("assets/icons/{}.png", iconName);
                std::shared_ptr<TextureResource> texture;
                const auto cachedID = textureIDs.find(path);
                if (cachedID != textureIDs.end()) {
                        texture = resourceManager.getResource<TextureResource>(cachedID->second);
                        if (!texture)
                                textureIDs.erase(cachedID);
                }

                if (!texture) {
                        TextureResourceLoadInfo loadInfo;
                        loadInfo.s_resourcePath = path;
                        texture = resourceManager.load<TextureResource>(loadInfo);
                }

                const GLuint textureID = texture ? texture->getTextureID() : 0;
                if (texture)
                        textureIDs.insert_or_assign(path, texture->getID());
                textureCache.emplace(cacheKey, textureID);
                return textureID;
        }

        std::string_view getNodeIconName(const Node *node) {
                if (typeid(*node) == typeid(MeshInstance3D))
                        return "mesh_instance3d";
                if (typeid(*node) == typeid(Light3D))
                        return "light3d";
                if (typeid(*node) == typeid(VoxelModel))
                        return "voxel_model";
                if (typeid(*node) == typeid(Node3D))
                        return "node3d";
                return "node";
        }

        bool renderSceneTreeMember(
                Node *node,
                Node *&selectedNode,
                ResourceManager &resourceManager,
                std::unordered_map<std::string, ResourceID> &textureIDs,
                std::unordered_map<std::string, unsigned int> &textureCache,
                const bool defaultOpen = false
        ) {
                if (!node)
                        return false;

                bool renameRequested = false;
                constexpr float buttonSize = 20.0f;
                const std::string itemId = std::to_string(node->getInstanceId());

                const EditorUI::TreeView::Item item{
                        .id = itemId,
                        .label = node->getName().c_str(),
                        .icon = getIconTexture(getNodeIconName(node), resourceManager, textureIDs, textureCache),
                        .hasChildren = node->hasChildren(),
                        .selected = node == selectedNode,
                        .defaultOpen = defaultOpen,
                        .trailingWidth = buttonSize,
                        .onSelect = [&] {
                                selectedNode = node;
                        },
                        .drawContextMenu = [&] {
                                if (ImGui::BeginPopupContextItem("##nodeContextMenu",
                                                                 ImGuiPopupFlags_MouseButtonRight)) {
                                        if (ImGui::MenuItem("Delete")) {
                                                node->getScene()->requestNodeAction(NodeDeleteRequest{
                                                        node->getInstanceId()
                                                });
                                        }
                                        if (ImGui::MenuItem("Rename")) {
                                                selectedNode = node;
                                                renameRequested = true;
                                        }
                                        if (ImGui::MenuItem("Add Child Node")) {
                                        }

                                        ImGui::EndPopup();
                                }
                        },
                        .drawTrailingWidget = [&] {
                                ImGui::InvisibleButton("##visibility", ImVec2(buttonSize, buttonSize));

                                if (ImGui::IsItemClicked())
                                        node->setVisible(!node->isVisible());

                                const ImVec2 buttonMin = ImGui::GetItemRectMin();
                                const ImVec2 buttonMax = ImGui::GetItemRectMax();
                                const ImU32 tint = node->isVisible()
                                                           ? IM_COL32(255, 255, 255, 255)
                                                           : IM_COL32(255, 255, 255, 80);

                                ImGui::GetWindowDrawList()->AddImage(
                                        static_cast<ImTextureID>(static_cast<intptr_t>(
                                                getIconTexture("visibility", resourceManager, textureIDs, textureCache)
                                        )),
                                        buttonMin,
                                        buttonMax,
                                        ImVec2(0, 0),
                                        ImVec2(1, 1),
                                        tint
                                );
                        }
                };

                EditorUI::TreeView::draw(item, [&] {
                        for (const auto &child: node->getChildren()) {
                                if (renderSceneTreeMember(
                                        child.get(),
                                        selectedNode,
                                        resourceManager,
                                        textureIDs,
                                        textureCache
                                ))
                                        renameRequested = true;
                        }
                });

                return renameRequested;
        }

        void drawImportFilePath(
                const char *id,
                const char *label,
                std::string &path,
                const std::filesystem::path &projectRoot,
                std::unordered_map<std::string, std::vector<char> > &textInputBuffers,
                const char *dialogTitle,
                const char *const*filters,
                const int filterCount,
                const char *filterDescription
        ) {
                ImGui::PushID(id);
                ImGui::TextUnformatted(label);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(-106.0f);
                inputString("##path", path, textInputBuffers, std::string("import.") + id);
                ImGui::SameLine();

                if (ImGui::Button("Browse...", ImVec2(100.0f, 0.0f))) {
                        const std::string initialPath = path.empty()
                                                                ? projectRoot.string()
                                                                : path;
                        const char *selectedPath = tinyfd_openFileDialog(
                                dialogTitle,
                                initialPath.c_str(),
                                filterCount,
                                filters,
                                filterDescription,
                                0
                        );
                        if (selectedPath != nullptr)
                                path = selectedPath;
                }

                ImGui::PopID();
        }

        std::filesystem::path requireImportSource(
                const std::string &path,
                const char *description
        ) {
                if (path.empty())
                        throw std::runtime_error(std::format("{} file is required.", description));

                const std::filesystem::path source = std::filesystem::absolute(path).lexically_normal();
                if (!std::filesystem::is_regular_file(source))
                        throw std::runtime_error(
                                std::format("{} file does not exist: {}", description, source.string()));

                return source;
        }

        class MeshImportPanel final : public EditorImportPanel {
        public:
                [[nodiscard]] const char *displayName() const override {
                        return "Mesh (OBJ)";
                }

                [[nodiscard]] bool hasOverwriteConflicts(
                        const std::filesystem::path &projectRoot
                ) const override {
                        const ImportPlan plan = getImportPlan(projectRoot);
                        return std::filesystem::exists(plan.resourceFile)
                               || std::any_of(
                                       plan.filesToCopy.begin(),
                                       plan.filesToCopy.end(),
                                       [](const auto &file) {
                                               return std::filesystem::exists(file.second);
                                       }
                               );
                }

                void drawOptions(
                        const std::filesystem::path &projectRoot,
                        std::unordered_map<std::string, std::vector<char> > &textInputBuffers
                ) override {
                        ImGui::TextDisabled("Choose an OBJ file and, optionally, its MTL material file.");

                        static const char *objFilters[] = {"*.obj"};
                        drawImportFilePath(
                                "mesh.obj",
                                "OBJ file",
                                m_objectPath,
                                projectRoot,
                                textInputBuffers,
                                "Choose Wavefront OBJ File",
                                objFilters,
                                1,
                                "Wavefront OBJ"
                        );

                        static const char *materialFilters[] = {"*.mtl"};
                        drawImportFilePath(
                                "mesh.mtl",
                                "MTL file (optional)",
                                m_materialPath,
                                projectRoot,
                                textInputBuffers,
                                "Choose Wavefront MTL File",
                                materialFilters,
                                1,
                                "Wavefront MTL"
                        );
                }

                std::string processImport(
                        const std::filesystem::path &projectRoot,
                        const bool overwriteExisting
                ) override {
                        const ImportPlan plan = getImportPlan(projectRoot);

                        if (!overwriteExisting && std::filesystem::exists(plan.resourceFile))
                                throw std::runtime_error(std::format(
                                        "A mesh resource with this name already exists: {}",
                                        plan.resourceFile.filename().string()
                                ));

                        for (const auto &file: plan.filesToCopy) {
                                const auto &destination = file.second;
                                if (!overwriteExisting && std::filesystem::exists(destination))
                                        throw std::runtime_error(std::format(
                                                "A file with this name already exists in .engine/meshes: {}",
                                                destination.filename().string()
                                        ));
                        }

                        for (const auto &[source, destination]: plan.filesToCopy) {
                                ResourceDirectories::copyFile(
                                        source.string(),
                                        destination.string(),
                                        overwriteExisting
                                );
                        }

                        ResourceSaver::saveMesh(plan.objectFile, plan.materialFile);
                        return "Model files imported and mesh resource saved.";
                }

        private:
                struct ImportPlan {
                        std::vector<std::pair<std::filesystem::path, std::filesystem::path> > filesToCopy;
                        std::filesystem::path objectFile;
                        std::filesystem::path materialFile;
                        std::filesystem::path resourceFile;
                };

                ImportPlan getImportPlan(
                        const std::filesystem::path &projectRoot
                ) const {
                        if (projectRoot.empty())
                                throw std::runtime_error("Open or create a project before importing.");

                        const std::filesystem::path objectSource = requireImportSource(m_objectPath, "OBJ");
                        std::optional<std::filesystem::path> materialSource;

                        if (!m_materialPath.empty())
                                materialSource = requireImportSource(m_materialPath, "MTL");

                        const Util::Directory meshDirectory = ResourceDirectories::getTypeFolder(projectRoot, "meshes");
                        ImportPlan plan{
                                .filesToCopy = {},
                                .objectFile = (meshDirectory.path() / objectSource.filename()).lexically_normal(),
                                .materialFile = materialSource
                                                        ? (meshDirectory.path() / materialSource->filename()).
                                                        lexically_normal()
                                                        : std::filesystem::path{},
                                .resourceFile = ResourceDirectories::getTypeFolder(projectRoot, "raw").path()
                                                / (objectSource.stem().string() + ".mesh")
                        };

                        const auto queueCopy = [&](const std::filesystem::path &source,
                                                   const std::filesystem::path &destination) {
                                if (source == destination)
                                        return;

                                const auto queued = std::find_if(
                                        plan.filesToCopy.begin(),
                                        plan.filesToCopy.end(),
                                        [&destination](const auto &file) {
                                                return file.second == destination;
                                        }
                                );
                                if (queued != plan.filesToCopy.end()) {
                                        if (queued->first == source)
                                                return;
                                        throw std::runtime_error(std::format(
                                                "Multiple model files have the same name: {}",
                                                destination.filename().string()
                                        ));
                                }

                                plan.filesToCopy.emplace_back(source, destination);
                        };

                        queueCopy(objectSource, plan.objectFile);
                        if (materialSource)
                                queueCopy(*materialSource, plan.materialFile);

                        return plan;
                }

                std::string m_objectPath;
                std::string m_materialPath;
        };

        class TextureImportPanel final : public EditorImportPanel {
        public:
                [[nodiscard]] const char *displayName() const override {
                        return "Texture";
                }

                void drawOptions(
                        const std::filesystem::path &projectRoot,
                        std::unordered_map<std::string, std::vector<char> > &textInputBuffers
                ) override {
                        ImGui::TextDisabled("Choose an image file to import as a texture.");

                        static const char *imageFilters[] = {
                                "*.png",
                                "*.jpg",
                                "*.jpeg",
                                "*.bmp",
                                "*.tga"
                        };
                        drawImportFilePath(
                                "texture.image",
                                "Image file",
                                m_imagePath,
                                projectRoot,
                                textInputBuffers,
                                "Choose Texture Image",
                                imageFilters,
                                static_cast<int>(std::size(imageFilters)),
                                "Image files"
                        );
                }

                [[nodiscard]] bool hasOverwriteConflicts(const std::filesystem::path &) const override {
                        return false;
                }

                std::string processImport(const std::filesystem::path &, bool) override {
                        throw std::runtime_error("Texture import is not implemented yet.");
                }

        private:
                std::string m_imagePath;
        };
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
        m_importPanels.emplace_back(std::make_unique<MeshImportPanel>());
        m_importPanels.emplace_back(std::make_unique<TextureImportPanel>());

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

        for (auto *setting: ProjectSettings::getByPrefix("runtime/")) {
                if (setting->s_sectionName == "System")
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
        Scene *scene = m_sceneManager.getCurrentScene();
        if (!scene || !scene->getRoot()) {
                ImGui::TextDisabled("No scene loaded");
                return;
        }

        const bool renameRequested = renderSceneTreeMember(
                scene->getRoot(),
                m_selectedNode,
                m_iconResourceManager,
                m_iconTextureIDs,
                m_iconTextureCache,
                true
        );

        if (ImGui::BeginPopupContextWindow(
                "##sceneContextMenu",
                ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems
        )) {
                if (ImGui::MenuItem("Create Node")) {
                }

                ImGui::EndPopup();
        }

        if (renameRequested) {
                getTextInputBuffer(
                        m_textInputBuffers,
                        "scene.renameNodeName",
                        m_selectedNode->getName(),
                        4096
                );
                ImGui::OpenPopup("Rename Node");
        }

        const ImGuiViewport *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(
                ImVec2(
                        viewport->Pos.x + viewport->Size.x * 0.5f,
                        viewport->Pos.y + viewport->Size.y * 0.5f
                ),
                ImGuiCond_Appearing,
                ImVec2(0.5f, 0.5f)
        );

        if (ImGui::BeginPopupModal("Rename Node", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::SetNextItemWidth(280.0f);
                std::vector<char> &renameNodeNameBuffer = m_textInputBuffers["scene.renameNodeName"];
                ImGui::InputText("##nodeName", renameNodeNameBuffer.data(), renameNodeNameBuffer.size());
                ImGui::SameLine();

                const GLuint checkTexture = getIconTexture(
                        "check",
                        m_iconResourceManager,
                        m_iconTextureIDs,
                        m_iconTextureCache
                );
                const bool confirmRename = checkTexture != 0
                                                   ? ImGui::ImageButton("##confirmRename", checkTexture,
                                                                        ImVec2(20.0f, 20.0f))
                                                   : ImGui::Button("OK", ImVec2(28.0f, 28.0f));

                if (confirmRename) {
                        scene->requestNodeAction(NodeRenameRequest{
                                .id = m_selectedNode->getInstanceId(),
                                .name = renameNodeNameBuffer.data()
                        });
                        ImGui::CloseCurrentPopup();
                }

                ImGui::SameLine();
                if (ImGui::Button("Cancel")) {
                        ImGui::CloseCurrentPopup();
                }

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
                                        std::filesystem::path(this->m_projectHubFolder) / this->m_projectHubName /
                                        "project.vfp";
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

void Editor::renderImportManagerWindow() {
        const auto runImport = [this](const bool overwriteExisting) {
                m_importStatus.clear();
                m_importFailed = false;
                try {
                        m_importStatus = m_importPanels[m_selectedImportPanel]->processImport(
                                m_activeProjectRoot,
                                overwriteExisting
                        );
                } catch (const std::exception &error) {
                        m_importStatus = std::format("Import failed: {}", error.what());
                        m_importFailed = true;
                        Util::Log::error(m_importStatus);
                }
        };

        if (ImGui::Begin("Import Manager", &m_showImportManager)) {
                if (m_importPanels.empty()) {
                        ImGui::TextDisabled("No importers are registered.");
                } else {
                        if (m_selectedImportPanel >= m_importPanels.size())
                                m_selectedImportPanel = 0;

                        if (ImGui::BeginCombo("Import type", m_importPanels[m_selectedImportPanel]->displayName())) {
                                for (std::size_t i = 0; i < m_importPanels.size(); ++i) {
                                        ImGui::PushID(static_cast<int>(i));

                                        const bool selected = i == m_selectedImportPanel;

                                        if (ImGui::Selectable(m_importPanels[i]->displayName(), selected)) {
                                                m_selectedImportPanel = i;
                                                m_importStatus.clear();
                                                m_importFailed = false;
                                        }

                                        if (selected)
                                                ImGui::SetItemDefaultFocus();

                                        ImGui::PopID();
                                }
                                ImGui::EndCombo();
                        }

                        ImGui::Separator();
                        m_importPanels[m_selectedImportPanel]->drawOptions(
                                m_activeProjectRoot,
                                m_textInputBuffers
                        );
                }

                ImGui::Separator();
                if (!m_importPanels.empty() && ImGui::Button("Import", ImVec2(-1.0f, 0.0f))) {
                        m_importStatus.clear();
                        m_importFailed = false;
                        try {
                                const auto &importPanel = m_importPanels[m_selectedImportPanel];
                                if (importPanel->hasOverwriteConflicts(m_activeProjectRoot))
                                        ImGui::OpenPopup("Overwrite Imported Files?");
                                else
                                        runImport(false);
                        } catch (const std::exception &error) {
                                m_importStatus = std::format("Import failed: {}", error.what());
                                m_importFailed = true;
                                Util::Log::error(m_importStatus);
                        }
                }

                ImGui::SetNextWindowSize(ImVec2(480.0f, 0.0f), ImGuiCond_Appearing);
                if (ImGui::BeginPopupModal(
                        "Overwrite Imported Files?",
                        nullptr,
                        ImGuiWindowFlags_None
                )) {
                        ImGui::TextWrapped(
                                "Imported files or the mesh resource already exist. Do you want to overwrite them?");
                        ImGui::Separator();
                        if (ImGui::Button("Overwrite")) {
                                runImport(true);
                                ImGui::CloseCurrentPopup();
                        }
                        ImGui::SameLine();
                        if (ImGui::Button("Cancel"))
                                ImGui::CloseCurrentPopup();
                        ImGui::EndPopup();
                }

                if (!m_importStatus.empty()) {
                        const ImVec4 statusColor = m_importFailed
                                                           ? ImVec4(1.0f, 0.35f, 0.35f, 1.0f)
                                                           : ImVec4(0.35f, 0.9f, 0.45f, 1.0f);
                        ImGui::TextColored(statusColor, "%s", m_importStatus.c_str());
                }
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
        ProjectSettings::setProjectRoot(projectRoot);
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

        if (this->m_showImportManager)
                this->renderImportManagerWindow();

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
                                                Platform::launchPlaytest(this->m_activeProjectRoot);
                                        } catch (const std::exception &error) {
                                                reportPlaytestError(error);
                                        }
                                }
                        }

                        if (ImGui::MenuItem("Open Import Manager")) {
                                this->m_showImportManager = true;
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
        const auto *viewport = ImGui::GetMainViewport();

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
        const std::filesystem::path projectFolder = std::filesystem::absolute(parentFolder / projectName).
                        lexically_normal();
        const Util::Directory directory{projectFolder};

        ResourceDirectories::getRawFolder(projectFolder);
        this->m_activeProjectPath = directory.file("project.vfp").path();
        this->m_activeProjectRoot = projectFolder;
        ProjectSettings::setProjectRoot(projectFolder);
        saveProject();
        initializeProjectSettings();
}
