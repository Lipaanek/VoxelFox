#include "catch_amalgamated.hpp"

#include "core/file_system/project_file_handler.hpp"
#include "project_hub/project_hub_service.hpp"

#include <chrono>
#include <filesystem>
#include <string>

namespace {
        class TemporaryDirectory {
        private:
                std::filesystem::path m_path;

        public:
                TemporaryDirectory() {
                        const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
                        m_path = std::filesystem::temp_directory_path() /
                                 ("voxelfox_project_hub_" + std::to_string(suffix));
                        std::filesystem::create_directories(m_path);
                }

                ~TemporaryDirectory() {
                        std::error_code error;
                        std::filesystem::remove_all(m_path, error);
                }

                [[nodiscard]] const std::filesystem::path &path() const {
                        return m_path;
                }
        };
}

TEST_CASE("Project hub creates a named project with default settings and raw resources folder") {
        TemporaryDirectory temporaryDirectory;
        ProjectHubService service;

        const std::filesystem::path projectFile =
                service.createProject(temporaryDirectory.path(), "My Game");
        const std::filesystem::path projectRoot = temporaryDirectory.path() / "My Game";

        CHECK(projectFile == projectRoot / "project.vfp");
        CHECK(std::filesystem::is_directory(projectRoot / ".engine" / "raw"));

        ProjectFileHandler handler{ ProjectFile{ .file = Util::File(projectFile) } };
        handler.load();
        const ProjectFileEnvironment environment = handler.getEnv();

        REQUIRE(environment.contains("Graphics"));
        CHECK(std::get<int>(environment.at("Graphics").at("Window Width").value) == 1920);
        CHECK(std::get<int>(environment.at("Graphics").at("Window Height").value) == 1080);
        CHECK(std::get<std::string>(environment.at("Graphics").at("Window Mode").value) == "Windowed");
}

TEST_CASE("Project hub rejects invalid project names and existing project folders") {
        TemporaryDirectory temporaryDirectory;
        ProjectHubService service;

        CHECK(service.createProject(temporaryDirectory.path(), "../outside").empty());
        std::filesystem::create_directory(temporaryDirectory.path() / "Existing");
        CHECK(service.createProject(temporaryDirectory.path(), "Existing").empty());
}

TEST_CASE("Project hub validates and normalizes selected project files") {
        TemporaryDirectory temporaryDirectory;
        ProjectHubService service;
        const auto projectFile = temporaryDirectory.path() / "project.vfp";
        ProjectFileHandler handler{
                ProjectFile{
                        .file = Util::File(projectFile),
                        .environment = {}
                }
        };
        handler.save();

        CHECK(service.validateProjectFile(projectFile) == std::filesystem::absolute(projectFile));
        CHECK(service.validateProjectFile(temporaryDirectory.path()).empty());
}
