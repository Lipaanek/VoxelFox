#include "catch_amalgamated.hpp"
#include "core/project_settings.hpp"

#include <chrono>
#include <filesystem>

TEST_CASE("ProjectSettings loads registered settings from a project file") {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path()
        / ("voxelfox_project_settings_tests_" + std::to_string(suffix))
        / "project.vfp";

    Util::File(path).writeText(
        "[Graphics]\n"
        "Window Width = 1280\n"
        "Window Height = 720\n"
        "MSAA Samples = 4\n"
        "Window Mode = \"Fullscreen\"\n"
    );

    ProjectSettings::loadProjectSettings(path);

    CHECK(ProjectSettings::get<int>("prs/window.width") == 1280);
    CHECK(ProjectSettings::get<int>("prs/window.height") == 720);
    CHECK(ProjectSettings::get<int>("prs/window.msaa") == 4);
    CHECK(ProjectSettings::get<std::string>("prs/window.mode") == "Fullscreen");

    ProjectSettings::set("prs/window.width", SettingsDescriptor {
        .s_registryName = "prs/window.width",
        .s_value = FieldValue { .value = 1920 }
    });
    ProjectSettings::set("prs/window.height", SettingsDescriptor {
        .s_registryName = "prs/window.height",
        .s_value = FieldValue { .value = 1080 }
    });
    ProjectSettings::set("prs/window.msaa", SettingsDescriptor {
        .s_registryName = "prs/window.msaa",
        .s_value = FieldValue { .value = 0 }
    });
    ProjectSettings::set("prs/window.mode", SettingsDescriptor {
        .s_registryName = "prs/window.mode",
        .s_value = FieldValue { .value = std::string { "Windowed" } }
    });

    std::filesystem::remove_all(path.parent_path());
}

TEST_CASE("ProjectSettings keeps the default for fields with mismatched types") {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path()
        / ("voxelfox_project_settings_type_tests_" + std::to_string(suffix))
        / "project.vfp";

    Util::File(path).writeText(
        "[Graphics]\n"
        "Window Width = \"not a number\"\n"
    );

    const auto originalWidth = ProjectSettings::get<int>("prs/window.width");
    ProjectSettings::loadProjectSettings(path);

    CHECK(ProjectSettings::get<int>("prs/window.width") == originalWidth);

    std::filesystem::remove_all(path.parent_path());
}

TEST_CASE("ProjectSettings exposes the active project root as a read-only system setting") {
    const auto projectRoot = std::filesystem::temp_directory_path() / "voxelfox_project_settings_root";

    ProjectSettings::setProjectRoot(projectRoot);

    CHECK(ProjectSettings::get<std::string>("runtime/project.path") == projectRoot.string());

    const auto runtimeSettings = ProjectSettings::getByPrefix("runtime/");
    REQUIRE(runtimeSettings.size() == 1);
    CHECK(runtimeSettings.front()->s_sectionName == "System");
    CHECK(runtimeSettings.front()->s_displayName == "Project Path");
    CHECK(HasFlag(runtimeSettings.front()->s_flags, SettingsFlags::ReadOnly));

    ProjectSettings::setProjectRoot({});
}
