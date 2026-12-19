#include "catch_amalgamated.hpp"

#include <memory>
#include <string>

#include "core/scripting/lua_api_registry.hpp"
#include "core/scripting/lua_engine.hpp"
#include "core/scene/scene.hpp"
#include "nodes/node3d.hpp"
#include "nodes/voxel.hpp"

TEST_CASE("Node scripts isolate lifecycle globals and expose Node3D methods") {
    Scene scene;
    auto root = std::make_unique<Node3D>("Root");
    auto firstNode = std::make_unique<Node3D>("First");
    auto secondNode = std::make_unique<Node3D>("Second");
    Node3D *first = firstNode.get();
    Node3D *second = secondNode.get();
    root->addChild(std::move(firstNode));
    root->addChild(std::move(secondNode));
    scene.setRoot(std::move(root));

    LuaApiRegistry registry = LuaApiRegistry::createDefault();
    scene.lua().registerApiBindings(registry, {});

    REQUIRE(first->setScript("tests/assets/node_instance_a.lua", {}).result == LoadResult::Success);
    REQUIRE(second->setScript("tests/assets/node_instance_b.lua", {}).result == LoadResult::Success);

    scene.lua().runReady();
    REQUIRE(first->getPosition() == glm::vec3(1.0f, 2.0f, 3.0f));
    REQUIRE(second->getPosition() == glm::vec3(4.0f, 5.0f, 6.0f));

    scene.lua().runUpdate(0.25f);
}

TEST_CASE("Node scripts can call named functions with Lua arguments") {
    Scene scene;
    auto root = std::make_unique<Node3D>("Root");
    Node3D *node = root.get();
    scene.setRoot(std::move(root));

    LuaApiRegistry registry = LuaApiRegistry::createDefault();
    scene.lua().registerApiBindings(registry, {});

    REQUIRE(node->setScript("tests/assets/script_call.lua", {}).result == LoadResult::Success);
    REQUIRE(node->script() != nullptr);
    REQUIRE(node->script()->call("no_op"));
    REQUIRE(node->script()->call("set_position_from_args", [](lua_State *state) {
        lua_pushnumber(state, 1.0);
        lua_pushnumber(state, 2.0);
        lua_pushnumber(state, 3.0);
    }));
    REQUIRE(node->getPosition() == glm::vec3(1.0f, 2.0f, 3.0f));
}
