#include "project_settings.hpp"

#include <cmath>
#include <format>
#include <stdexcept>
#include <utility>

namespace {
    template<typename T>
    const T& getSettingValue(
        const ProjectSettings& settings,
        const std::string& groupName,
        const std::string& fieldName
    ) {
        for (const auto& group : settings.groups) {
            if (group.name != groupName) {
                continue;
            }

            for (const auto& settingsField : group.fields) {
                if (settingsField.field.name != fieldName) {
                    continue;
                }

                if (const auto* value = std::get_if<T>(&settingsField.field.fieldValue.value)) {
                    return *value;
                }

                throw std::runtime_error(std::format(
                    "Project setting '{}' in section '{}' has an incompatible value type",
                    fieldName,
                    groupName
                ));
            }
        }

        throw std::logic_error(std::format(
            "Default project setting '{}' in section '{}' is missing",
            fieldName,
            groupName
        ));
    }

    void validateRuntimeSettings(const RuntimeProjectSettings& settings) {
        if (settings.applicationName.empty()) {
            throw std::runtime_error("Project Name cannot be empty");
        }

        if (settings.displayMode == ProjectDisplayMode::Windowed
            && (settings.resolutionWidth <= 0 || settings.resolutionHeight <= 0)) {
            throw std::runtime_error("Windowed resolution width and height must be greater than zero");
        }

        switch (settings.msaaSamples) {
            case 0:
            case 2:
            case 4:
            case 8:
            case 16:
                break;
            default:
                throw std::runtime_error(std::format(
                    "Unsupported MSAA sample count: {}",
                    settings.msaaSamples
                ));
        }

        const Vec3 color = settings.screenClearColor;
        if (!std::isfinite(color.x) || !std::isfinite(color.y) || !std::isfinite(color.z)
            || color.x < 0.0 || color.x > 1.0
            || color.y < 0.0 || color.y > 1.0
            || color.z < 0.0 || color.z > 1.0) {
            throw std::runtime_error("Screen Clear Color components must be finite values between 0 and 1");
        }
    }
}

void readProjectSettings(const ProjectFile& projectFile, ProjectSettings& settings) {
    ProjectSettings pendingSettings = settings;
    for (auto& group : pendingSettings.groups) {
        const auto section = projectFile.environment.find(group.name);
        if (section == projectFile.environment.end()) {
            continue;
        }

        for (auto& settingsField : group.fields) {
            const auto field = section->second.find(settingsField.field.name);
            if (field == section->second.end()) {
                continue;
            }

            if (field->second.value.index() != settingsField.field.fieldValue.value.index()) {
                throw std::runtime_error(std::format(
                    "Project setting '{}' in section '{}' has an incompatible value type",
                    settingsField.field.name,
                    group.name
                ));
            }

            settingsField.field.fieldValue = field->second;
        }
    }

    settings = std::move(pendingSettings);
}

void writeProjectSettings(const ProjectFileHandler& projectFileHandler, const ProjectSettings& settings) {
    projectFileHandler.removeVariable("Graphics", "Fullscreen");
    for (const auto& group : settings.groups) {
        projectFileHandler.addSection(group.name);
        for (const auto& settingsField : group.fields) {
            projectFileHandler.addVariable(
                group.name,
                settingsField.field.name,
                settingsField.field.fieldValue
            );
        }
    }
}

RuntimeProjectSettings toRuntimeProjectSettings(const ProjectSettings& settings) {
    const int displayModeValue = getSettingValue<int>(settings, "Graphics", "Display Mode");
    ProjectDisplayMode displayMode {};
    switch (displayModeValue) {
        case static_cast<int>(ProjectDisplayMode::Maximized):
            displayMode = ProjectDisplayMode::Maximized;
            break;
        case static_cast<int>(ProjectDisplayMode::Windowed):
            displayMode = ProjectDisplayMode::Windowed;
            break;
        case static_cast<int>(ProjectDisplayMode::Fullscreen):
            displayMode = ProjectDisplayMode::Fullscreen;
            break;
        default:
            throw std::runtime_error(std::format("Unsupported Display Mode value: {}", displayModeValue));
    }

    RuntimeProjectSettings runtimeSettings {
        .applicationName = getSettingValue<std::string>(settings, "Application", "Project Name"),
        .resolutionWidth = getSettingValue<int>(settings, "Graphics", "Resolution Width"),
        .resolutionHeight = getSettingValue<int>(settings, "Graphics", "Resolution Height"),
        .displayMode = displayMode,
        .vsyncEnabled = getSettingValue<bool>(settings, "Graphics", "V-Sync Enabled"),
        .msaaSamples = getSettingValue<int>(settings, "Graphics", "MSAA Samples"),
        .screenClearColor = getSettingValue<Vec3>(settings, "Graphics", "Screen Clear Color")
    };
    validateRuntimeSettings(runtimeSettings);
    return runtimeSettings;
}

RuntimeProjectSettings loadRuntimeProjectSettings(const std::filesystem::path& projectPath) {
    ProjectFile projectFile {
        .file = Util::File(projectPath),
        .environment = {}
    };
    const ProjectFileHandler projectFileHandler { projectFile };
    projectFileHandler.load();

    ProjectSettings projectSettings;
    readProjectSettings(projectFile, projectSettings);
    return toRuntimeProjectSettings(projectSettings);
}
