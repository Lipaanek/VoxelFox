#include "catch_amalgamated.hpp"
#include "core/file_system/scene_file_handler.hpp"

#include <chrono>
#include <filesystem>
#include <string>

namespace {
    std::filesystem::path temporaryScenePath(const std::string& prefix) {
        const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
        return std::filesystem::temp_directory_path()
            / (prefix + std::to_string(suffix))
            / "scene.vfs";
    }
}

TEST_CASE("SceneFileHandler reads nested arrays through the universal handler") {
    const auto path = temporaryScenePath("voxelfox_scene_read_tests_");
    Util::File(path).writeText(
        "# Scene\n"
        "[node]\n"
        "name = \"Root\"\n"
        "position = [0, 2, -5]\n"
        "matrix = [\n"
        "    [1, 0],\n"
        "    [0, 1]\n"
        "]\n"
        "visible = true\n"
    );

    const SceneFile scene = SceneFileHandler { Util::File(path) }.read();
    REQUIRE(scene.size() == 1);
    CHECK(scene[0].s_name == "node");
    CHECK(std::get<std::string>(scene[0].s_properties.at("name").value) == "Root");
    CHECK(std::get<bool>(scene[0].s_properties.at("visible").value));

    const auto& position = std::get<SceneFileValue::Array>(
        scene[0].s_properties.at("position").value
    );
    REQUIRE(position.size() == 3);
    CHECK(std::get<int>(position[1].value) == 2);

    const auto& matrix = std::get<SceneFileValue::Array>(
        scene[0].s_properties.at("matrix").value
    );
    REQUIRE(matrix.size() == 2);
    const auto& firstRow = std::get<SceneFileValue::Array>(matrix[0].value);
    REQUIRE(firstRow.size() == 2);
    CHECK(std::get<int>(firstRow[0].value) == 1);
    CHECK(std::get<int>(firstRow[1].value) == 0);

    std::filesystem::remove_all(path.parent_path());
}

TEST_CASE("SceneFileHandler writes and reads scene values") {
    const auto path = temporaryScenePath("voxelfox_scene_write_tests_");

    SceneSection node {
        .s_name = "node",
        .s_properties = {}
    };
    node.s_properties.emplace(
        "matrix",
        SceneFileValue {
            .value = SceneFileValue::Array {
                SceneFileValue {
                    .value = SceneFileValue::Array {
                        SceneFileValue { .value = 1.0 },
                        SceneFileValue { .value = 0.0 }
                    }
                },
                SceneFileValue {
                    .value = SceneFileValue::Array {
                        SceneFileValue { .value = 0.0 },
                        SceneFileValue { .value = 1.0 }
                    }
                }
            }
        }
    );

    const SceneFile scene { node };
    const SceneFileHandler handler { Util::File(path) };
    handler.write(scene);

    const SceneFile loaded = handler.read();
    REQUIRE(loaded.size() == 1);
    const auto& matrix = std::get<SceneFileValue::Array>(
        loaded[0].s_properties.at("matrix").value
    );
    REQUIRE(matrix.size() == 2);
    const auto& secondRow = std::get<SceneFileValue::Array>(matrix[1].value);
    CHECK(std::get<double>(secondRow[0].value) == 0.0);
    CHECK(std::get<double>(secondRow[1].value) == 1.0);

    std::filesystem::remove_all(path.parent_path());
}
