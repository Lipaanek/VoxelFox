#pragma once

#include <memory>

#include "core/camera/camera.hpp"
#include "core/gui/ui_renderer.hpp"
#include "core/scripting/lua_api_registry.hpp"
#include "core/scripting/lua_engine.hpp"
#include "core/util/event_bus.hpp"

class SceneManager;
class Window;
class InputSystem;
class Scene;

struct EnvironmentObjects {
        SceneManager &s_sceneManager;
        Window &s_window;
        InputSystem &s_inputSystem;
        Camera &s_camera;
        LuaApiRegistry s_luaRegistry = LuaApiRegistry::createDefault();
        InputMapScope s_inputMapScope = InputMapScope::Runtime;
};

class Environment {
protected:
        SceneManager &m_sceneManager;
        Window &m_window;
        InputSystem &m_inputSystem;
        Camera &m_camera;

        LuaApiRegistry m_luaRegistry;
        LuaEngine m_luaEngine;

        Util::EventBus m_eventBus{};

public:
        explicit Environment(const EnvironmentObjects &objects);

        virtual ~Environment() = default;

        Environment(const Environment &) = delete;

        Environment &operator=(const Environment &) = delete;

        virtual void update(float dt);

        virtual void render();

        void setScene(std::unique_ptr<Scene> scene) const;
};