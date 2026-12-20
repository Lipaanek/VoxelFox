#include "catch_amalgamated.hpp"
#include "core/file_system/file_systeM_filtering.hpp"

#include <chrono>
#include <filesystem>

TEST_CASE("extension file filtering") {
    REQUIRE(FileFiltering::isExcluded(
        std::filesystem::__cxx11::u8path("project.vfp")) == true
        );

    REQUIRE(FileFiltering::isExcluded(
        std::filesystem::__cxx11::u8path("image.png")) == false
        );
}

TEST_CASE("file extension matching") {
    REQUIRE(FileFiltering::hasExtension(
        std::filesystem::__cxx11::u8path("scripts/main.lua"), ".lua") == true
        );

    REQUIRE(FileFiltering::hasExtension(
        std::filesystem::__cxx11::u8path("scripts/main.txt"), ".lua") == false
        );

    REQUIRE(FileFiltering::hasExtension(
        std::filesystem::__cxx11::u8path("scripts/main.MESH"), ".mesh") == true
        );
}

TEST_CASE("directory file filtering") {
    REQUIRE(FileFiltering::isExcluded(
        std::filesystem::__cxx11::u8path("root/.engine/")) == true
        );
}

TEST_CASE("engine directory is visible while other hidden directories stay excluded") {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = std::filesystem::temp_directory_path()
        / ("voxelfox_filtering_tests_" + std::to_string(suffix));
    const auto engineDirectory = root / ".engine";
    std::filesystem::create_directories(engineDirectory);

    REQUIRE_FALSE(FileFiltering::isExcluded(engineDirectory));
    REQUIRE(FileFiltering::isExcluded(root / ".other"));
    REQUIRE(FileFiltering::isExcluded(engineDirectory / "meshes"));

    std::filesystem::remove_all(root);
}

TEST_CASE("file filtering combined") {
    REQUIRE(FileFiltering::isExcluded(
        std::filesystem::__cxx11::u8path(".DS_Store")) == true
        );

    REQUIRE(FileFiltering::isExcluded(
        std::filesystem::__cxx11::u8path("engine.exe")) == true
        );

    REQUIRE(FileFiltering::isExcluded(
        std::filesystem::__cxx11::u8path("opengl.dll")) == true
        );

    REQUIRE(FileFiltering::isExcluded(
        std::filesystem::__cxx11::u8path(".git/")) == true
        );
}