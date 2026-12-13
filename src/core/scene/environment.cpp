#include "environment.hpp"

#include <utility>

#include "imgui.h"
#include "core/input/input_system.hpp"
#include "../renderer/render_context.hpp"
#include "../scene/scene.hpp"
#include "../scene/scene_manager.hpp"

Environment::Environment(const EnvironmentObjects &objects)
        : m_sceneManager(objects.s_sceneManager), m_window(objects.s_window), m_inputSystem(objects.s_inputSystem),
          m_camera(objects.s_camera),
          m_luaRegistry(objects.s_luaRegistry) {
        m_luaEngine.registerApiBindings(
                m_luaRegistry,
                {
                        .camera = &m_camera,
                        .inputSystem = &m_inputSystem,
                        .inputMapScope = objects.s_inputMapScope,
                        .eventBus = &m_eventBus
                }
        );
}

void Environment::update(const float dt) {
        m_sceneManager.update(dt);
}

void Environment::render() {
        m_sceneManager.render();
}

void Environment::setScene(std::unique_ptr<Scene> scene) const {
        if (scene)
                scene->lua().registerApiBindings(
                        m_luaRegistry,
                        {
                                .camera = &m_camera,
                                .inputSystem = &m_inputSystem,
                                .eventBus = &scene->eventBus()
                        }
                );

        m_sceneManager.setScene(std::move(scene));
}
