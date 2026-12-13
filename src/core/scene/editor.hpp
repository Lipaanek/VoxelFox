#pragma once

#include "Environment.hpp"
#include "core/project_settings.hpp"

#include <filesystem>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/file_system/project_file_handler.hpp"
#include "core/resources/resource_manager.hpp"
#include "nodes/node.hpp"

class LuaScript;

class EditorImportPanel {
public:
        virtual ~EditorImportPanel() = default;

        [[nodiscard]] virtual const char *displayName() const = 0;

        [[nodiscard]] virtual bool hasOverwriteConflicts(
                const std::filesystem::path &projectRoot
        ) const = 0;

        virtual void drawOptions(
                const std::filesystem::path &projectRoot,
                std::unordered_map<std::string, std::vector<char> > &textInputBuffers
        ) = 0;

        virtual std::string processImport(
                const std::filesystem::path &projectRoot,
                bool overwriteExisting
        ) = 0;
};

class Editor : public Environment {
private:
        std::vector<std::unique_ptr<LuaScript> > m_editorScripts;
        ProjectFileHandler m_projectFileHandler{ProjectFile{.file = Util::File("project.vfp")}};
        std::filesystem::path m_activeProjectPath;
        std::filesystem::path m_activeProjectRoot;

        ResourceManager m_iconResourceManager;
        std::unordered_map<std::string, ResourceID> m_iconTextureIDs;
        std::unordered_map<std::string, unsigned int> m_iconTextureCache;
        std::unordered_map<std::string, std::vector<char> > m_textInputBuffers;

        std::unordered_map<std::string, std::vector<SettingsDescriptor *> > m_projectSettingsGroups{};
        std::unordered_map<std::string, std::vector<SettingsDescriptor *> > m_engineSettingsGroups{};

        bool m_showProjectSettings = false;
        bool m_showEngineSettings = false;
        bool m_showProjectHub = true;
        bool m_showImportManager = false;

        std::vector<std::unique_ptr<EditorImportPanel> > m_importPanels;
        std::size_t m_selectedImportPanel = 0;
        std::string m_importStatus;
        bool m_importFailed = false;

        std::string m_projectHubFolder;
        std::string m_projectHubName = "New Game Project";
        std::string m_projectHubError;

        void createProject(const std::filesystem::path &parentFolder, const std::string &projectName);

        void renderProjectHub();

        void renderSceneView();

        Node *m_selectedNode = nullptr;

public:
        Editor(
                SceneManager &sceneManager,
                Window &window,
                InputSystem &inputSystem,
                Camera &camera
        );

        void update(float dt) override;

        void initializeProjectSettings();

        void initializeEngineSettings();

        void loadProject(const std::string &filePath);

protected:
        void renderImportManagerWindow();

        void renderUi() override;

        // Methods for rendering specific windows
        void renderProjectSettingsWindow();

        void renderEngineSettingsWindow();

        void saveProject();

        void saveEngineSettings();
};
