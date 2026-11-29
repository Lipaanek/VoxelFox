#include "catch_amalgamated.hpp"
#include "core/project_settings.hpp"

#include <utility>

namespace {
    void setValue(
        ProjectFile& projectFile,
        const std::string& sectionName,
        const std::string& fieldName,
        FieldValue value
    ) {
        projectFile.environment[sectionName].insert_or_assign(fieldName, std::move(value));
    }
}

TEST_CASE("Project settings default to maximized mode and ignore the legacy Fullscreen field") {
    ProjectFile projectFile {
        .file = Util::File("unused.vfp"),
        .environment = {}
    };
    setValue(projectFile, "Graphics", "Fullscreen", FieldValue { .value = true });

    ProjectSettings settings;
    readProjectSettings(projectFile, settings);
    const RuntimeProjectSettings runtimeSettings = toRuntimeProjectSettings(settings);

    CHECK(runtimeSettings.displayMode == ProjectDisplayMode::Maximized);
}

TEST_CASE("Saving project settings replaces the legacy Fullscreen field") {
    ProjectFile projectFile {
        .file = Util::File("unused.vfp"),
        .environment = {}
    };
    const ProjectFileHandler projectFileHandler { projectFile };
    projectFileHandler.addSection("Graphics");
    projectFileHandler.addVariable("Graphics", "Fullscreen", FieldValue { .value = true });

    const ProjectSettings settings;
    writeProjectSettings(projectFileHandler, settings);

    const ProjectSection& graphics = projectFile.environment.at("Graphics");
    CHECK_FALSE(graphics.contains("Fullscreen"));
    CHECK(std::get<int>(graphics.at("Display Mode").value)
        == static_cast<int>(ProjectDisplayMode::Maximized));
}

TEST_CASE("Project settings map runtime graphics values from the project file") {
    ProjectFile projectFile {
        .file = Util::File("unused.vfp"),
        .environment = {}
    };
    setValue(projectFile, "Application", "Project Name", FieldValue {
        .value = std::string("Test Game")
    });
    setValue(projectFile, "Graphics", "Display Mode", FieldValue {
        .value = static_cast<int>(ProjectDisplayMode::Windowed)
    });
    setValue(projectFile, "Graphics", "Resolution Width", FieldValue { .value = 1280 });
    setValue(projectFile, "Graphics", "Resolution Height", FieldValue { .value = 720 });
    setValue(projectFile, "Graphics", "V-Sync Enabled", FieldValue { .value = false });
    setValue(projectFile, "Graphics", "MSAA Samples", FieldValue { .value = 4 });
    setValue(projectFile, "Graphics", "Screen Clear Color", FieldValue {
        .value = Vec3 { .x = 0.1, .y = 0.2, .z = 0.3 }
    });

    ProjectSettings settings;
    readProjectSettings(projectFile, settings);
    const RuntimeProjectSettings runtimeSettings = toRuntimeProjectSettings(settings);

    CHECK(runtimeSettings.applicationName == "Test Game");
    CHECK(runtimeSettings.displayMode == ProjectDisplayMode::Windowed);
    CHECK(runtimeSettings.resolutionWidth == 1280);
    CHECK(runtimeSettings.resolutionHeight == 720);
    CHECK_FALSE(runtimeSettings.vsyncEnabled);
    CHECK(runtimeSettings.msaaSamples == 4);
    CHECK(runtimeSettings.screenClearColor.x == 0.1);
    CHECK(runtimeSettings.screenClearColor.y == 0.2);
    CHECK(runtimeSettings.screenClearColor.z == 0.3);
}

TEST_CASE("Project settings reject incompatible and unsupported runtime values") {
    ProjectFile projectFile {
        .file = Util::File("unused.vfp"),
        .environment = {}
    };
    setValue(projectFile, "Graphics", "Display Mode", FieldValue { .value = 99 });

    ProjectSettings settings;
    readProjectSettings(projectFile, settings);
    CHECK_THROWS(toRuntimeProjectSettings(settings));

    setValue(projectFile, "Graphics", "Display Mode", FieldValue {
        .value = static_cast<int>(ProjectDisplayMode::Windowed)
    });
    setValue(projectFile, "Graphics", "Resolution Width", FieldValue { .value = 0 });
    ProjectSettings invalidResolutionSettings;
    readProjectSettings(projectFile, invalidResolutionSettings);
    CHECK_THROWS(toRuntimeProjectSettings(invalidResolutionSettings));

    setValue(projectFile, "Graphics", "V-Sync Enabled", FieldValue { .value = 1 });
    ProjectSettings incompatibleSettings;
    CHECK_THROWS(readProjectSettings(projectFile, incompatibleSettings));
}
