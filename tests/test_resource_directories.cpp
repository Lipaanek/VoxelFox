#include "catch_amalgamated.hpp"

#include "core/file_system/voxelfox_file_handler.hpp"
#include "core/project_settings.hpp"
#include "core/resources/resource_directories.hpp"
#include "core/resources/resource_saver.hpp"

#include <chrono>
#include <filesystem>
#include <string>
#include <system_error>

namespace {
    class TemporaryDirectory {
    public:
        explicit TemporaryDirectory(const std::string& prefix) {
            const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
            m_path = std::filesystem::temp_directory_path()
                / (prefix + std::to_string(suffix));
            std::filesystem::create_directories(m_path);
        }

        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(m_path, error);
        }

        [[nodiscard]] const std::filesystem::path& path() const {
            return m_path;
        }

    private:
        std::filesystem::path m_path;
    };

    class CurrentDirectoryGuard {
    public:
        explicit CurrentDirectoryGuard(const std::filesystem::path& path)
            : m_previousPath(std::filesystem::current_path()) {
            std::filesystem::current_path(path);
        }

        ~CurrentDirectoryGuard() {
            std::error_code error;
            std::filesystem::current_path(m_previousPath, error);
        }

    private:
        std::filesystem::path m_previousPath;
    };

    class ProjectRootGuard {
    public:
        ~ProjectRootGuard() {
            ProjectSettings::setProjectRoot({});
        }
    };
}

TEST_CASE("ResourceDirectories creates raw and type folders under the project root") {
    TemporaryDirectory temporaryDirectory("voxelfox_resource_directories_");
    const auto projectRoot = temporaryDirectory.path() / "project";

    const auto rawFolder = ResourceDirectories::getRawFolder(projectRoot);
    const auto meshFolder = ResourceDirectories::getTypeFolder(projectRoot, "mesh_resources");
    const auto lightFolder = ResourceDirectories::getTypeFolder(projectRoot, "light_resources");

    CHECK(rawFolder.path() == projectRoot / ".engine" / "raw");
    CHECK(meshFolder.path() == projectRoot / ".engine" / "mesh_resources");
    CHECK(lightFolder.path() == projectRoot / ".engine" / "light_resources");
    CHECK(std::filesystem::is_directory(rawFolder.path()));
    CHECK(std::filesystem::is_directory(meshFolder.path()));
    CHECK(std::filesystem::is_directory(lightFolder.path()));
}

TEST_CASE("ResourceDirectories reuses existing folders and creates type folders lazily") {
    TemporaryDirectory temporaryDirectory("voxelfox_resource_directory_reuse_");
    const auto projectRoot = temporaryDirectory.path() / "project";
    const auto engineRoot = projectRoot / ".engine";
    const auto meshPath = engineRoot / "mesh_resources";
    std::filesystem::create_directories(meshPath);
    Util::File(meshPath / "marker.txt").writeText("preserve");

    const auto firstLookup = ResourceDirectories::getTypeFolder(projectRoot, "mesh_resources");
    const auto secondLookup = ResourceDirectories::getTypeFolder(projectRoot, "mesh_resources");

    CHECK(firstLookup.path() == secondLookup.path());
    CHECK(Util::File::read((meshPath / "marker.txt").string()) == "preserve");
    CHECK_FALSE(std::filesystem::exists(engineRoot / "raw"));
}

TEST_CASE("ResourceDirectories uses the supplied project root instead of the current directory") {
    TemporaryDirectory temporaryDirectory("voxelfox_resource_directory_root_");
    const auto projectRoot = temporaryDirectory.path() / "project";
    const auto workingDirectory = temporaryDirectory.path() / "working";
    std::filesystem::create_directories(workingDirectory);

    const CurrentDirectoryGuard currentDirectoryGuard(workingDirectory);
    const auto rawFolder = ResourceDirectories::getRawFolder(projectRoot);

    CHECK(rawFolder.path() == projectRoot / ".engine" / "raw");
    CHECK(std::filesystem::is_directory(projectRoot / ".engine" / "raw"));
    CHECK_FALSE(std::filesystem::exists(workingDirectory / ".engine"));
}

TEST_CASE("ResourceDirectories rejects resource folder names that escape the engine folder") {
    TemporaryDirectory temporaryDirectory("voxelfox_resource_directory_invalid_name_");
    const auto projectRoot = temporaryDirectory.path() / "project";

    CHECK_THROWS(ResourceDirectories::getTypeFolder(projectRoot, "../outside"));
    CHECK_FALSE(std::filesystem::exists(temporaryDirectory.path() / "outside"));
}

TEST_CASE("ResourceSaver writes imported OBJ and MTL paths to the mesh resource") {
    TemporaryDirectory temporaryDirectory("voxelfox_resource_saver_");
    ProjectRootGuard projectRootGuard;
    const auto projectRoot = temporaryDirectory.path() / "project";
    ProjectSettings::setProjectRoot(projectRoot);

    const auto objectFile = projectRoot / ".engine" / "meshes" / "model.obj";
    const auto materialFile = projectRoot / ".engine" / "meshes" / "model.mtl";
    ResourceSaver::saveMesh(objectFile, materialFile);

    const auto resourceFile = projectRoot / ".engine" / "raw" / "model.mesh";
    REQUIRE(std::filesystem::exists(resourceFile));

    Document document = VoxelFoxFileHandler::readFile(Util::File(resourceFile));
    Section* section = VoxelFoxFileHandler::getSection(document, "Data");
    REQUIRE(section != nullptr);

    const Field* objectField = VoxelFoxFileHandler::getField(*section, "obj");
    const Field* materialField = VoxelFoxFileHandler::getField(*section, "mat");
    REQUIRE(objectField != nullptr);
    REQUIRE(materialField != nullptr);

    const std::filesystem::path savedObjectPath(std::get<std::string>(objectField->fieldValue.value));
    const std::filesystem::path savedMaterialPath(std::get<std::string>(materialField->fieldValue.value));
    CHECK(savedObjectPath.is_relative());
    CHECK(savedMaterialPath.is_relative());
    CHECK((resourceFile.parent_path() / savedObjectPath).lexically_normal() == objectFile);
    CHECK((resourceFile.parent_path() / savedMaterialPath).lexically_normal() == materialFile);
}
