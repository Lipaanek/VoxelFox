#pragma once

#include "core/readable_files/project_file_handler.hpp"

#include <filesystem>
#include <format>
#include <string>
#include <vector>

#include "core/engine_config.hpp"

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

enum class ProjectDisplayMode : int {
    Maximized = 0,
    Windowed = 1,
    Fullscreen = 2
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
                        .name = "Display Mode",
                        .fieldValue = {
                            .value = static_cast<int>(ProjectDisplayMode::Maximized)
                        }
                    },
                    .dropdownOptions = {
                        { .label = "Maximized", .value = static_cast<int>(ProjectDisplayMode::Maximized) },
                        { .label = "Windowed", .value = static_cast<int>(ProjectDisplayMode::Windowed) },
                        { .label = "Fullscreen", .value = static_cast<int>(ProjectDisplayMode::Fullscreen) }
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

struct RuntimeProjectSettings {
    std::string applicationName;
    int resolutionWidth;
    int resolutionHeight;
    ProjectDisplayMode displayMode;
    bool vsyncEnabled;
    int msaaSamples;
    Vec3 screenClearColor;
};

void readProjectSettings(const ProjectFile& projectFile, ProjectSettings& settings);
void writeProjectSettings(const ProjectFileHandler& projectFileHandler, const ProjectSettings& settings);
RuntimeProjectSettings toRuntimeProjectSettings(const ProjectSettings& settings);
RuntimeProjectSettings loadRuntimeProjectSettings(const std::filesystem::path& projectPath);
