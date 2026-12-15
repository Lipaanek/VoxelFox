#include "catch_amalgamated.hpp"

#include "project_hub/startup_options.hpp"

#include <string>
#include <vector>

namespace {
        StartupOptions parse(std::vector<std::string> arguments) {
                std::vector<char *> argv;
                argv.reserve(arguments.size());
                for (std::string &argument: arguments)
                        argv.push_back(argument.data());

                return parseStartupArguments(static_cast<int>(argv.size()), argv.data());
        }
}

TEST_CASE("Startup defaults to the project hub") {
        const StartupOptions options = parse({ "voxelfox.exe" });

        CHECK(options.mode == StartupMode::ProjectHub);
        CHECK_FALSE(options.projectPath);
}

TEST_CASE("Editor startup requires a project file argument") {
        const StartupOptions options = parse({
                "voxelfox.exe",
                "--editor",
                "--project",
                "C:\\Projects\\My Game\\project.vfp"
        });

        CHECK(options.mode == StartupMode::Editor);
        REQUIRE(options.projectPath);
        CHECK(*options.projectPath == "C:\\Projects\\My Game\\project.vfp");
        CHECK_THROWS(parse({ "voxelfox.exe", "--editor" }));
}

TEST_CASE("Project paths without an explicit mode and duplicate modes are rejected") {
        CHECK_THROWS(parse({ "voxelfox.exe", "--project", "project.vfp" }));
        CHECK_THROWS(parse({ "voxelfox.exe", "--editor", "--playback", "--project", "project.vfp" }));
}

TEST_CASE("Playback and export keep their project-root argument behavior") {
        const StartupOptions playback = parse({
                "voxelfox.exe",
                "--playback",
                "--project",
                "C:\\Projects\\My Game"
        });
        const StartupOptions exportMode = parse({ "voxelfox.exe", "--export" });

        CHECK(playback.mode == StartupMode::Playback);
        REQUIRE(playback.projectPath);
        CHECK(*playback.projectPath == std::filesystem::path("C:\\Projects\\My Game"));
        CHECK(exportMode.mode == StartupMode::Export);
        CHECK_FALSE(exportMode.projectPath);
}
