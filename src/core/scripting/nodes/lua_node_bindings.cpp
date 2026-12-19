#include "lua_node_bindings.hpp"

#include <lua.hpp>
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <string>

#include "../../scene/scene.hpp"
#include "../../../nodes/node.hpp"
#include "../../../nodes/node3d.hpp"
#include "../../../nodes/mesh_instance_3d.hpp"
#include "../../../nodes/voxel.hpp"
#include "../../../nodes/light_3d.hpp"
#include "../vector/lua_vector3.hpp"

namespace {
        struct LuaNodeReference {
                Scene *scene;
                std::int64_t instanceId;
        };

        struct LuaSceneReference {
                Scene *scene;
        };

        Node *resolveNode(lua_State *L) {
                const auto *reference = static_cast<const LuaNodeReference *>(
                        lua_touserdata(L, lua_upvalueindex(1))
                );
                if (!reference || !reference->scene)
                        return luaL_error(L, "Node reference is not attached to a scene"), nullptr;

                Node *node = reference->scene->findNode(reference->instanceId);
                if (!node)
                        luaL_error(L, "Node reference is no longer in the scene tree");
                return node;
        }

        Scene *resolveScene(lua_State *L) {
                Scene *scene = static_cast<Scene *>(lua_touserdata(L, lua_upvalueindex(1)));
                if (!scene)
                        luaL_error(L, "Scene reference is not available");
                return scene;
        }

        glm::vec3 readVector3(lua_State *L, int index) {
                luaL_checktype(L, index, LUA_TTABLE);
                const int table = lua_absindex(L, index);
                lua_getfield(L, table, "x");
                lua_getfield(L, table, "y");
                lua_getfield(L, table, "z");
                const glm::vec3 value{
                        static_cast<float>(luaL_optnumber(L, -3, 0.0)),
                        static_cast<float>(luaL_optnumber(L, -2, 0.0)),
                        static_cast<float>(luaL_optnumber(L, -1, 0.0))
                };
                lua_pop(L, 3);
                return value;
        }

        void pushBoundFunction(lua_State *L, Scene &scene, std::int64_t instanceId,
                               lua_CFunction function) {
                auto *reference = static_cast<LuaNodeReference *>(
                        lua_newuserdata(L, sizeof(LuaNodeReference))
                );
                reference->scene = &scene;
                reference->instanceId = instanceId;
                lua_pushcclosure(L, function, 1);
        }

        void setBoundFunction(lua_State *L, Scene &scene, std::int64_t instanceId,
                              const char *name, lua_CFunction function) {
                pushBoundFunction(L, scene, instanceId, function);
                lua_setfield(L, -2, name);
        }

        void pushNodeObject(lua_State *L, const Node &node);
        void pushSceneObject(lua_State *L, Scene &scene);

        int nodeSetVisible(lua_State *L) {
                resolveNode(L)->setVisible(lua_toboolean(L, 1) != 0);
                return 0;
        }

        int nodeIsVisible(lua_State *L) {
                lua_pushboolean(L, resolveNode(L)->isVisible());
                return 1;
        }

        int nodeHasChildren(lua_State *L) {
                lua_pushboolean(L, resolveNode(L)->hasChildren());
                return 1;
        }

        int nodeGetChild(lua_State *L) {
                Node *node = resolveNode(L);
                const char *name = luaL_checkstring(L, 1);
                Node *child = node->getChild(name);
                if (!child) {
                        lua_pushnil(L);
                        return 1;
                }
                pushNodeObject(L, *child);
                return 1;
        }

        int nodeGetChildren(lua_State *L) {
                Node *node = resolveNode(L);
                const auto &children = node->getChildren();
                lua_createtable(L, static_cast<int>(children.size()), 0);
                int index = 1;
                for (const auto &child : children) {
                        pushNodeObject(L, *child);
                        lua_seti(L, -2, index++);
                }
                return 1;
        }

        int nodeGetName(lua_State *L) {
                const std::string &name = resolveNode(L)->getName();
                lua_pushlstring(L, name.data(), name.size());
                return 1;
        }

        int nodeSetName(lua_State *L) {
                resolveNode(L)->setName(luaL_checkstring(L, 1));
                return 0;
        }

        int nodeGetInstanceId(lua_State *L) {
                lua_pushinteger(L, resolveNode(L)->getInstanceId());
                return 1;
        }

        int nodeGetScene(lua_State *L) {
                Scene *scene = resolveNode(L)->getScene();
                if (!scene) {
                        lua_pushnil(L);
                        return 1;
                }
                pushSceneObject(L, *scene);
                return 1;
        }

        int nodeGetParent(lua_State *L) {
                Node *parent = resolveNode(L)->getParent();
                if (!parent) {
                        lua_pushnil(L);
                        return 1;
                }
                pushNodeObject(L, *parent);
                return 1;
        }

        int nodeSetScene(lua_State *L) {
                const LuaSceneReference *reference = static_cast<const LuaSceneReference *>(
                        lua_touserdata(L, lua_upvalueindex(2))
                );
                (void)reference;
                return 0;
        }

        int nodeSetSceneFromArgument(lua_State *L) {
                Node *node = resolveNode(L);
                luaL_checktype(L, 1, LUA_TTABLE);
                lua_getmetatable(L, 1);
                lua_getfield(L, -1, "__voxelfox_scene");
                if (lua_isnil(L, -1))
                        return luaL_error(L, "set_scene expects a Scene");
                Scene *scene = static_cast<Scene *>(lua_touserdata(L, -1));
                lua_pop(L, 2);
                node->setScene(scene);
                return 0;
        }

        int nodeAddChild(lua_State *L) {
                Node *node = resolveNode(L);
                luaL_checktype(L, 1, LUA_TTABLE);
                lua_getmetatable(L, 1);
                lua_getfield(L, -1, "__voxelfox_node");
                if (lua_isnil(L, -1))
                        return luaL_error(L, "add_child expects a Node");
                const LuaNodeReference *reference = static_cast<const LuaNodeReference *>(
                        lua_touserdata(L, -1)
                );
                lua_pop(L, 2);
                if (!reference || !reference->scene)
                        return luaL_error(L, "Child is not attached to a scene");
                Node *child = reference->scene->findNode(reference->instanceId);
                if (!child)
                        return luaL_error(L, "Child reference is no longer in the scene tree");
                if (child == node)
                        return luaL_error(L, "A node cannot be added as its own child");

                std::unique_ptr<Node> detached;
                if (Node *parent = child->getParent()) {
                        detached = parent->detachChild(child);
                } else if (reference->scene->getRoot() == child) {
                        detached = reference->scene->takeRoot();
                }
                if (!detached)
                        return luaL_error(L, "Child node is not owned by a scene tree");
                node->addChild(std::move(detached));
                return 0;
        }

        int nodeRemoveChild(lua_State *L) {
                Node *node = resolveNode(L);
                luaL_checktype(L, 1, LUA_TTABLE);
                lua_getmetatable(L, 1);
                lua_getfield(L, -1, "__voxelfox_node");
                if (lua_isnil(L, -1))
                        return luaL_error(L, "remove_child expects a Node");
                const LuaNodeReference *reference = static_cast<const LuaNodeReference *>(
                        lua_touserdata(L, -1)
                );
                lua_pop(L, 2);
                if (!reference)
                        return luaL_error(L, "Child reference is invalid");
                Node *child = reference->scene ? reference->scene->findNode(reference->instanceId) : nullptr;
                if (!child)
                        return luaL_error(L, "Child reference is no longer in the scene tree");
                node->detachChild(child);
                return 0;
        }

        int nodeSetPosition(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *node3D = dynamic_cast<Node3D *>(node)) {
                        node3D->setPosition(readVector3(L, 1));
                        return 0;
                }
                return luaL_error(L, "set_position is only available on Node3D");
        }

        int nodeSetScale(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *node3D = dynamic_cast<Node3D *>(node)) {
                        node3D->setScale(readVector3(L, 1));
                        return 0;
                }
                return luaL_error(L, "set_scale is only available on Node3D");
        }

        int nodeSetRotation(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *node3D = dynamic_cast<Node3D *>(node)) {
                        const glm::vec3 rotation = readVector3(L, 1);
                        node3D->setRotation(glm::quat(rotation));
                        return 0;
                }
                return luaL_error(L, "set_rotation is only available on Node3D");
        }

        int nodeGetPosition(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *node3D = dynamic_cast<Node3D *>(node)) {
                        const glm::vec3 value = node3D->getPosition();
                        LuaVector3Bindings::pushVector3(L, value.x, value.y, value.z);
                        return 1;
                }
                return luaL_error(L, "get_position is only available on Node3D");
        }

        int nodeGetGlobalPosition(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *node3D = dynamic_cast<Node3D *>(node)) {
                        const glm::vec3 value = node3D->getGlobalMatrix()[3];
                        LuaVector3Bindings::pushVector3(L, value.x, value.y, value.z);
                        return 1;
                }
                return luaL_error(L, "get_global_position is only available on Node3D");
        }

        int nodeGetRotation(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *node3D = dynamic_cast<Node3D *>(node)) {
                        const glm::vec3 value = glm::eulerAngles(node3D->getRotation());
                        LuaVector3Bindings::pushVector3(L, value.x, value.y, value.z);
                        return 1;
                }
                return luaL_error(L, "get_rotation is only available on Node3D");
        }

        int meshSetColor(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *mesh = dynamic_cast<MeshInstance3D *>(node)) {
                        const glm::vec3 value = readVector3(L, 1);
                        mesh->setColor(value);
                        return 0;
                }
                return luaL_error(L, "set_color is only available on MeshInstance3D");
        }

        int meshGetColor(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *mesh = dynamic_cast<MeshInstance3D *>(node)) {
                        const glm::vec3 value = mesh->getColor();
                        LuaVector3Bindings::pushVector3(L, value.x, value.y, value.z);
                        return 1;
                }
                return luaL_error(L, "get_color is only available on MeshInstance3D");
        }

        int voxelSetSize(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *voxel = dynamic_cast<Voxel *>(node)) {
                        voxel->setSize(static_cast<float>(luaL_checknumber(L, 1)));
                        return 0;
                }
                return luaL_error(L, "set_size is only available on Voxel");
        }

        int voxelGetSize(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *voxel = dynamic_cast<Voxel *>(node)) {
                        lua_pushnumber(L, voxel->getSize());
                        return 1;
                }
                return luaL_error(L, "get_size is only available on Voxel");
        }

        int lightSetType(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *light = dynamic_cast<Light3D *>(node)) {
                        const lua_Integer value = luaL_checkinteger(L, 1);
                        light->setLightType(value == 0 ? LightType::Directional : LightType::Point);
                        return 0;
                }
                return luaL_error(L, "set_light_type is only available on Light3D");
        }

        int lightSetDirection(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *light = dynamic_cast<Light3D *>(node)) {
                        light->setLightDirection(readVector3(L, 1));
                        return 0;
                }
                return luaL_error(L, "set_light_direction is only available on Light3D");
        }

        int lightSetColor(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *light = dynamic_cast<Light3D *>(node)) {
                        light->setColor(readVector3(L, 1));
                        return 0;
                }
                return luaL_error(L, "set_color is only available on Light3D");
        }

        int lightSetEnergy(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *light = dynamic_cast<Light3D *>(node)) {
                        light->setEnergy(static_cast<float>(luaL_checknumber(L, 1)));
                        return 0;
                }
                return luaL_error(L, "set_energy is only available on Light3D");
        }

        int lightSetRange(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *light = dynamic_cast<Light3D *>(node)) {
                        light->setRange(static_cast<float>(luaL_checknumber(L, 1)));
                        return 0;
                }
                return luaL_error(L, "set_range is only available on Light3D");
        }

        int lightGetType(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *light = dynamic_cast<Light3D *>(node)) {
                        lua_pushinteger(L, light->getLightType() == LightType::Directional ? 0 : 1);
                        return 1;
                }
                return luaL_error(L, "get_light_type is only available on Light3D");
        }

        int lightGetDirection(lua_State *L) {
                Node *node = resolveNode(L);
                if (auto *light = dynamic_cast<Light3D *>(node)) {
                        const glm::vec3 value = light->getLightDirection();
                        LuaVector3Bindings::pushVector3(L, value.x, value.y, value.z);
                        return 1;
                }
                return luaL_error(L, "get_light_direction is only available on Light3D");
        }

        void pushNodePrototype(lua_State *L, const Node &node) {
                Scene *scene = node.getScene();
                if (!scene)
                        luaL_error(L, "Cannot create a Lua reference for a node outside a scene");

                lua_createtable(L, 0, 32);
                setBoundFunction(L, *scene, node.getInstanceId(), "set_visible", nodeSetVisible);
                setBoundFunction(L, *scene, node.getInstanceId(), "is_visible", nodeIsVisible);
                setBoundFunction(L, *scene, node.getInstanceId(), "has_children", nodeHasChildren);
                setBoundFunction(L, *scene, node.getInstanceId(), "get_child", nodeGetChild);
                setBoundFunction(L, *scene, node.getInstanceId(), "get_children", nodeGetChildren);
                setBoundFunction(L, *scene, node.getInstanceId(), "get_name", nodeGetName);
                setBoundFunction(L, *scene, node.getInstanceId(), "set_name", nodeSetName);
                setBoundFunction(L, *scene, node.getInstanceId(), "get_instance_id", nodeGetInstanceId);
                setBoundFunction(L, *scene, node.getInstanceId(), "get_scene", nodeGetScene);
                setBoundFunction(L, *scene, node.getInstanceId(), "get_parent", nodeGetParent);
                setBoundFunction(L, *scene, node.getInstanceId(), "add_child", nodeAddChild);
                setBoundFunction(L, *scene, node.getInstanceId(), "remove_child", nodeRemoveChild);
                setBoundFunction(L, *scene, node.getInstanceId(), "set_scene", nodeSetSceneFromArgument);

                if (dynamic_cast<const Node3D *>(&node)) {
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_position", nodeSetPosition);
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_scale", nodeSetScale);
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_rotation", nodeSetRotation);
                        setBoundFunction(L, *scene, node.getInstanceId(), "get_position", nodeGetPosition);
                        setBoundFunction(L, *scene, node.getInstanceId(), "get_global_position", nodeGetGlobalPosition);
                        setBoundFunction(L, *scene, node.getInstanceId(), "get_rotation", nodeGetRotation);
                }
                if (dynamic_cast<const MeshInstance3D *>(&node)) {
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_color", meshSetColor);
                        setBoundFunction(L, *scene, node.getInstanceId(), "get_color", meshGetColor);
                }
                if (dynamic_cast<const Voxel *>(&node)) {
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_size", voxelSetSize);
                        setBoundFunction(L, *scene, node.getInstanceId(), "get_size", voxelGetSize);
                }
                if (dynamic_cast<const Light3D *>(&node)) {
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_light_type", lightSetType);
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_light_direction", lightSetDirection);
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_color", lightSetColor);
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_energy", lightSetEnergy);
                        setBoundFunction(L, *scene, node.getInstanceId(), "set_range", lightSetRange);
                        setBoundFunction(L, *scene, node.getInstanceId(), "get_light_type", lightGetType);
                        setBoundFunction(L, *scene, node.getInstanceId(), "get_light_direction", lightGetDirection);
                }

                lua_pushvalue(L, -1);
                lua_setfield(L, -2, "__index");

                auto *reference = static_cast<LuaNodeReference *>(
                        lua_newuserdata(L, sizeof(LuaNodeReference))
                );
                reference->scene = scene;
                reference->instanceId = node.getInstanceId();
                lua_setfield(L, -2, "__voxelfox_node");
        }

        void pushNodeObject(lua_State *L, const Node &node) {
                pushNodePrototype(L, node);
                lua_newtable(L);
                lua_pushvalue(L, -2);
                lua_setmetatable(L, -2);
                lua_remove(L, -2);
        }

        int sceneFindNode(lua_State *L) {
                Scene *scene = resolveScene(L);
                Node *node = scene->findNode(luaL_checkinteger(L, 1));
                if (!node) {
                        lua_pushnil(L);
                        return 1;
                }
                pushNodeObject(L, *node);
                return 1;
        }

        int sceneSetRoot(lua_State *L) {
                Scene *scene = resolveScene(L);
                luaL_checktype(L, 1, LUA_TTABLE);
                lua_getmetatable(L, 1);
                lua_getfield(L, -1, "__voxelfox_node");
                if (lua_isnil(L, -1))
                        return luaL_error(L, "set_root expects a Node");
                const LuaNodeReference *reference = static_cast<const LuaNodeReference *>(
                        lua_touserdata(L, -1)
                );
                lua_pop(L, 2);
                if (!reference || !reference->scene)
                        return luaL_error(L, "Node reference is invalid");

                Node *node = reference->scene->findNode(reference->instanceId);
                if (!node)
                        return luaL_error(L, "Node reference is no longer in the scene tree");
                if (scene->getRoot() == node)
                        return 0;

                std::unique_ptr<Node> detached;
                if (Node *parent = node->getParent())
                        detached = parent->detachChild(node);
                else if (reference->scene->getRoot() == node)
                        detached = reference->scene->takeRoot();
                if (!detached)
                        return luaL_error(L, "Node is not owned by a scene tree");
                scene->setRoot(std::move(detached));
                return 0;
        }

        int sceneGetRoot(lua_State *L) {
                Scene *scene = resolveScene(L);
                if (!scene->getRoot()) {
                        lua_pushnil(L);
                        return 1;
                }
                pushNodeObject(L, *scene->getRoot());
                return 1;
        }

        void pushScenePrototype(lua_State *L, Scene &scene) {
                lua_createtable(L, 0, 3);
                lua_pushlightuserdata(L, &scene);
                lua_pushcclosure(L, sceneFindNode, 1);
                lua_setfield(L, -2, "find_node");
                lua_pushlightuserdata(L, &scene);
                lua_pushcclosure(L, sceneSetRoot, 1);
                lua_setfield(L, -2, "set_root");
                lua_pushlightuserdata(L, &scene);
                lua_pushcclosure(L, sceneGetRoot, 1);
                lua_setfield(L, -2, "get_root");
                lua_pushvalue(L, -1);
                lua_setfield(L, -2, "__index");
                lua_pushlightuserdata(L, &scene);
                lua_setfield(L, -2, "__voxelfox_scene");
        }

        void pushSceneObject(lua_State *L, Scene &scene) {
                pushScenePrototype(L, scene);
                lua_newtable(L);
                lua_pushvalue(L, -2);
                lua_setmetatable(L, -2);
                lua_remove(L, -2);
        }
} // namespace

void LuaNodeBindings::pushSceneObject(lua_State *L, Scene &scene) {
        ::pushSceneObject(L, scene);
}

void LuaNodeBindings::pushNodePrototype(lua_State *L, const Node &node) {
        ::pushNodePrototype(L, node);
}
