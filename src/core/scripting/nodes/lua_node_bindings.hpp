#pragma once

#include <cstdint>

struct lua_State;

class Node;
class Scene;

namespace LuaNodeBindings {
        void pushNodePrototype(lua_State *L, const Node &node);
        void pushSceneObject(lua_State *L, Scene &scene);
}
