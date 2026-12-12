#pragma once

#include "../core/scene/scene_manager.hpp"
#include "project/project_session.hpp"
#include "selection/selection_manager.hpp"

struct EditorContext {
    SelectionManager s_selectionManager {};
    //ProjectSession s_projectSession;

    SceneManager& s_sceneManager;
    Window& s_window;
    InputSystem& s_input;
    Camera& s_camera;

    EditorContext(SceneManager& sceneManager, Window& window, InputSystem& input, Camera& camera)
        : s_sceneManager(sceneManager), s_window(window), s_input(input), s_camera(camera) {}
};
