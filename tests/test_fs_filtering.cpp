#include "catch_amalgamated.hpp"
#include "core/file_system/file_systeM_filtering.hpp"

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
}

TEST_CASE("directory file filtering") {
    REQUIRE(FileFiltering::isExcluded(
        std::filesystem::__cxx11::u8path("root/.engine/")) == true
        );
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