#include "catch_amalgamated.hpp"

#include <lua.hpp>

#include "core/scripting/lua_api_registry.hpp"
#include "core/scripting/lua_engine.hpp"

TEST_CASE("Lua API registry exposes only the documented base registration") {
    LuaApiRegistry registry = LuaApiRegistry::createDefault();
    LuaEngine engine;
    engine.registerApiBindings(registry, {});

    REQUIRE(luaL_dostring(engine.state(), "return Camera") == LUA_OK);
    REQUIRE(lua_isnil(engine.state(), -1));
    lua_pop(engine.state(), 1);
    REQUIRE(luaL_dostring(engine.state(), "return Input") == LUA_OK);
    REQUIRE(lua_isnil(engine.state(), -1));
    lua_pop(engine.state(), 1);
    REQUIRE(luaL_dostring(engine.state(), "return Vector2") == LUA_OK);
    REQUIRE(lua_isnil(engine.state(), -1));
    lua_pop(engine.state(), 1);
}
