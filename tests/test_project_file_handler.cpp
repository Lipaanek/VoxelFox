#include "catch_amalgamated.hpp"
#include "core/readable_files/project_file_handler.hpp"

#include <chrono>
#include <filesystem>

TEST_CASE("ProjectFileHandler saves updated project values") {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = std::filesystem::temp_directory_path()
        / ("voxelfox_project_file_tests_" + std::to_string(suffix));

    ProjectFile project{ Util::File(root / "My Project" / "project.vfp"), {} };
    ProjectFileHandler handler{ project };

    handler.addSection("application");
    handler.addVariable("application", "project_name", FieldValue {
        .value = std::string{ "Old name" }
    });
    handler.addVariable("application", "project_name", FieldValue {
        .value = std::string{ "My Project" }
    });
    handler.addVariable("application", "version", FieldValue {
        .value = std::string{ "1.9.1" }
    });
    handler.save();

    const std::string contents = Util::File::read((root / "My Project" / "project.vfp").string());
    REQUIRE(contents.find("[application]") != std::string::npos);
    REQUIRE(contents.find("project_name = \"My Project\"") != std::string::npos);
    REQUIRE(contents.find("version = \"1.9.1\"") != std::string::npos);

    handler.removeSection("application");
    handler.save();
    REQUIRE(Util::File::read((root / "My Project" / "project.vfp").string()) == "# VoxelFox project\n");

    std::filesystem::remove_all(root);
}

TEST_CASE("ProjectFileHandler loads sections and typed values from a file") {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path()
        / ("voxelfox_project_file_load_tests_" + std::to_string(suffix))
        / "project.vfp";

    ProjectFile source{ Util::File(path), {} };
    ProjectFileHandler sourceHandler{ source };
    sourceHandler.addSection("application");
    sourceHandler.addVariable("application", "name", FieldValue {
        .value = std::string{ "A ; quoted name\nnext" }
    });
    sourceHandler.addVariable("application", "version", FieldValue { .value = 1 });
    sourceHandler.addVariable("application", "scale", FieldValue { .value = 1.5 });
    sourceHandler.addVariable("application", "enabled", FieldValue { .value = true });
    sourceHandler.save();

    ProjectFile loaded{ Util::File("unused.vfp"), {} };
    ProjectFileHandler loadedHandler{ loaded };
    loadedHandler.load(path);

    const ProjectSection& application = loaded.environment.at("application");
    CHECK(std::get<std::string>(application.at("name").value) == "A ; quoted name\nnext");
    CHECK(std::get<int>(application.at("version").value) == 1);
    CHECK(std::get<double>(application.at("scale").value) == 1.5);
    CHECK(std::get<bool>(application.at("enabled").value));
    REQUIRE(loaded.file.path() == path);

    std::filesystem::remove_all(path.parent_path());
}

TEST_CASE("ProjectFileHandler reads the example project settings") {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path()
        / ("voxelfox_project_example_tests_" + std::to_string(suffix))
        / "project.vfp";

    Util::File(path).writeText(
        "# VoxelFox project\n"
        "[Graphics]\n"
        "Screen Clear Color = vec3(0.0, 0.0, 0.0)\n"
        "V-Sync Enabled = true\n"
        "Resolution Height = 1080\n"
        "Resolution Width = 1920\n"
        "Fullscreen = true\n"
        "\n"
        "[Application]\n"
        "Project Version = \"1.0\"\n"
        "Description = \"New project made in VoxelFox 1.9.1.\"\n"
        "Project Name = \"New Game Project\"\n"
    );

    ProjectFile project { .file = Util::File(path), .environment = {} };
    const ProjectFileHandler handler { project };
    handler.load();

    REQUIRE(project.environment.size() == 2);
    const ProjectSection& graphics = project.environment.at("Graphics");
    const Vec3 clearColor = std::get<Vec3>(graphics.at("Screen Clear Color").value);
    CHECK(clearColor.x == 0.0);
    CHECK(clearColor.y == 0.0);
    CHECK(clearColor.z == 0.0);
    CHECK(std::get<bool>(graphics.at("V-Sync Enabled").value));
    CHECK(std::get<int>(graphics.at("Resolution Height").value) == 1080);
    CHECK(std::get<int>(graphics.at("Resolution Width").value) == 1920);
    CHECK(std::get<bool>(graphics.at("Fullscreen").value));

    const ProjectSection& application = project.environment.at("Application");
    CHECK(std::get<std::string>(application.at("Project Version").value) == "1.0");
    CHECK(std::get<std::string>(application.at("Description").value)
        == "New project made in VoxelFox 1.9.1.");
    CHECK(std::get<std::string>(application.at("Project Name").value) == "New Game Project");
    REQUIRE(project.file.path() == path);

    std::filesystem::remove_all(path.parent_path());
}

TEST_CASE("ProjectFileHandler rejects malformed project values without replacing the environment") {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path()
        / ("voxelfox_invalid_project_tests_" + std::to_string(suffix))
        / "project.vfp";

    const auto previousPath = path.parent_path() / "previous.vfp";
    ProjectFile project{ Util::File(previousPath), {} };
    ProjectFileHandler handler{ project };
    handler.addSection("existing");
    handler.addVariable("existing", "value", FieldValue { .value = 7 });
    Util::Directory(path.parent_path()).file("project.vfp", "[broken\n");

    REQUIRE_THROWS(handler.load(path));
    REQUIRE(std::get<int>(project.environment.at("existing").at("value").value) == 7);
    REQUIRE(project.file.path() == previousPath);

    std::filesystem::remove_all(path.parent_path());
}

TEST_CASE("ProjectFileHandler reads legacy semicolon comments through the universal handler") {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path()
        / ("voxelfox_legacy_project_tests_" + std::to_string(suffix))
        / "project.vfp";

    Util::File(path).writeText(
        "; Legacy project file\n"
        "[application]\n"
        "project_name = \"Name; kept\" ; inline comment\n"
        "enabled = true\n"
    );

    ProjectFile project { .file = Util::File(path), .environment = {} };
    const ProjectFileHandler handler { project };
    handler.load();

    CHECK(std::get<std::string>(
        project.environment.at("application").at("project_name").value
    ) == "Name; kept");
    CHECK(std::get<bool>(project.environment.at("application").at("enabled").value));

    std::filesystem::remove_all(path.parent_path());
}
