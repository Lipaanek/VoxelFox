#include "catch_amalgamated.hpp"

#include <chrono>
#include <filesystem>
#include <memory>

#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

#include "core/scene/scene.hpp"
#include "core/file_system/scene_file_handler.hpp"
#include "editor/services/scene_saver_service.hpp"
#include "nodes/mesh_instance_3d.hpp"
#include "nodes/node3d.hpp"

namespace {
        std::filesystem::path temporaryProjectPath(const std::string &prefix) {
                const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
                return std::filesystem::temp_directory_path() / (prefix + std::to_string(suffix));
        }

        SceneFileValue stringValue(const std::string &value) {
                return SceneFileValue{.value = value};
        }
}

TEST_CASE("SceneSaverService round-trips nodes, properties, and depth-first parents") {
        const std::filesystem::path projectRoot = temporaryProjectPath("voxelfox_scene_saver_roundtrip_");
        std::filesystem::create_directories(projectRoot);

        auto scene = std::make_unique<Scene>();
        auto root = std::make_unique<Node3D>("3D Scene");
        auto parent = std::make_unique<Node3D>("Parent");
        auto mesh = std::make_unique<MeshInstance3D>("My mesh");
        mesh->setPosition(glm::vec3(1.0f, 2.0f, 3.0f));
        mesh->setRotation(glm::quat(glm::radians(glm::vec3(0.0f, 90.0f, 0.0f))));
        mesh->setScale(glm::vec3(2.0f, 3.0f, 4.0f));
        mesh->setColor(glm::vec3(0.2f, 0.4f, 0.6f));
        parent->addChild(std::move(mesh));
        root->addChild(std::move(parent));
        scene->setRoot(std::move(root));

        const SceneFile saved = SceneSaverService::serializeScene(*scene, projectRoot);
        REQUIRE(saved.size() == 3);
        CHECK(saved[0].s_name == "Root");
        CHECK(std::get<std::string>(saved[0].s_properties.at("type").value) == "Node3D");
        CHECK(saved[1].s_name == "Node");
        CHECK(std::get<std::string>(saved[2].s_properties.at("parent").value) == "Parent");

        const auto &rotation = std::get<SceneFileValue::Array>(
                saved[2].s_properties.at("rotation").value
        );
        REQUIRE(rotation.size() == 3);
        CHECK(std::get<double>(rotation[1].value) == Catch::Approx(90.0).margin(0.05));

        const Path scenePath = projectRoot / "example.vfscene";
        const SceneFileHandler handler{Util::File(scenePath)};
        handler.write(saved);
        const SceneFile loadedFile = handler.read();
        const std::unique_ptr<Scene> loaded = SceneSaverService::deserializeScene(loadedFile, projectRoot);
        REQUIRE(loaded);
        const auto *loadedRoot = dynamic_cast<const Node3D *>(loaded->getRoot());
        REQUIRE(loadedRoot);
        const Node *loadedParent = loadedRoot->getChild("Parent");
        REQUIRE(loadedParent);
        const auto *loadedMesh = dynamic_cast<const MeshInstance3D *>(loadedParent->getChild("My mesh"));
        REQUIRE(loadedMesh);
        CHECK(loadedMesh->getPosition().x == Catch::Approx(1.0f));
        CHECK(loadedMesh->getPosition().y == Catch::Approx(2.0f));
        CHECK(loadedMesh->getPosition().z == Catch::Approx(3.0f));
        CHECK(loadedMesh->getScale().z == Catch::Approx(4.0f));
        CHECK(loadedMesh->getColor().y == Catch::Approx(0.4f));
        CHECK(glm::degrees(glm::eulerAngles(loadedMesh->getRotation())).y == Catch::Approx(90.0f).margin(0.05f));

        std::filesystem::remove_all(projectRoot);
}

TEST_CASE("SceneSaverService rejects duplicate node names") {
        const std::filesystem::path projectRoot = temporaryProjectPath("voxelfox_scene_saver_duplicate_");
        std::filesystem::create_directories(projectRoot);

        Scene scene;
        auto root = std::make_unique<Node3D>("Repeated");
        root->addChild(std::make_unique<MeshInstance3D>("Repeated"));
        scene.setRoot(std::move(root));

        CHECK_THROWS(SceneSaverService::serializeScene(scene, projectRoot));
        std::filesystem::remove_all(projectRoot);
}

TEST_CASE("SceneSaverService rejects invalid parents and paths outside the project") {
        const std::filesystem::path projectRoot = temporaryProjectPath("voxelfox_scene_saver_paths_");
        const std::filesystem::path outside = temporaryProjectPath("voxelfox_scene_saver_outside_");
        std::filesystem::create_directories(projectRoot);
        std::filesystem::create_directories(outside);

        SceneFile invalidParent{
                SceneSection{
                        .s_name = "Root",
                        .s_properties = {
                                {"type", stringValue("Node")},
                                {"name", stringValue("Root")}
                        }
                },
                SceneSection{
                        .s_name = "Node",
                        .s_properties = {
                                {"type", stringValue("Node")},
                                {"name", stringValue("Child")},
                                {"parent", stringValue("Missing")}
                        }
                }
        };
        CHECK_THROWS(SceneSaverService::deserializeScene(invalidParent, projectRoot));
        CHECK(SceneSaverService::isWithinProjectRoot(projectRoot, projectRoot / "Scenes"));
        CHECK_FALSE(SceneSaverService::isWithinProjectRoot(projectRoot, outside));

        std::filesystem::remove_all(projectRoot);
        std::filesystem::remove_all(outside);
}
