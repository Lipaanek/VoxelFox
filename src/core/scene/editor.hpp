#pragma once

#include "Environment.hpp"
#include "core/readable_files/project_file_handler.hpp"
#include "core/readable_files/voxelfox_file_handler.hpp"

#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <vector>

#include "core/engine_config.hpp"

class LuaScript;

struct SettingsField {
    Field field;
    bool multilineText = false;
    struct DropdownOption {
        std::string label;
        int value;
    };
    std::vector<DropdownOption> dropdownOptions = {};
};

struct SettingsGroup {
    std::string name;
    std::vector<SettingsField> fields;
};

struct ProjectSettings {
    std::vector<SettingsGroup> groups = {
        {
            .name = "Application",
            .fields = {
                {
                    .field = {
                        .name = "Project Name",
                        .fieldValue = {.value = "New Game Project"}
                    }
                },
                {
                    .field = {
                        .name = "Description",
                        .fieldValue = {
                            .value = std::format(
                                "New project made in VoxelFox {}.",
                                EngineConfig::ENGINE_VERSION
                            )
                        }
                    },
                    .multilineText = true
                },
                {
                    .field = {
                        .name = "Project Version",
                        .fieldValue = {.value = "1.0"}
                    }
                }
            }
        },
        {
            .name = "Graphics",
            .fields = {
                {
                    .field = {
                        .name = "Fullscreen",
                        .fieldValue = {.value = true}
                    }
                },
                {
                    .field = {
                        .name = "Resolution Width",
                        .fieldValue = {.value = 1920}
                    }
                },
                {
                    .field = {
                        .name = "Resolution Height",
                        .fieldValue = {.value = 1080}
                    }
                },
                {
                    .field = {
                        .name = "V-Sync Enabled",
                        .fieldValue = {.value = true}
                    }
                },
                {
                    .field = {
                        .name = "MSAA Samples",
                        .fieldValue = {.value = 2}
                    },
                    .dropdownOptions = {
                        { .label = "0x", .value = 0 },
                        { .label = "2x", .value = 2 },
                        { .label = "4x", .value = 4 },
                        { .label = "8x", .value = 8 },
                        { .label = "16x", .value = 16 }
                    }
                },
                {
                    .field = {
                        .name = "Screen Clear Color",
                        .fieldValue = {
                            .value = Vec3 { .x = 0.0, .y = 0.0, .z = 0.0 }
                        }
                    }
                }
            }
        }
    };
};

class Editor : public Environment {
private:
    std::vector<std::unique_ptr<LuaScript> > m_editorScripts;
    ProjectFile m_projectFile;
    ProjectFileHandler m_projectFileHandler;
    std::filesystem::path m_activeProjectPath;

    bool m_showProjectSettings = false;
    bool m_showProjectHub = true;
    std::string m_projectHubFolder;
    std::string m_projectHubName = "New Game Project";
    std::string m_projectHubError;

    ProjectSettings m_projectSettings;

    void createProject(const std::filesystem::path& parentFolder, const std::string& projectName);
    void renderProjectHub();

public:
    Editor(
        SceneManager &sceneManager,
        Window &window,
        InputSystem &inputSystem,
        Camera &camera
    );

    void update(float dt) override;

    ProjectFileHandler &getProjectFileHandler() noexcept;

    void loadProject(const std::string &filePath);

    void saveProjectAs(const std::string &filePath);

protected:
    void renderEditorUI() override;

    // Methods for rendering specific windows
    void renderProjectSettingsWindow();

    void saveProject() const;
};
