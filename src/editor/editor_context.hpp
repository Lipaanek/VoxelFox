#pragma once

#include "../core/scene/scene_manager.hpp"
#include "selection/selection_manager.hpp"

struct WindowStates {
        bool s_showImportManager = false;
        bool s_saveProject = false;
        bool s_saveScene = false;
        bool s_newScene = false;
        bool s_saveSceneAs = false;
        bool s_openScene = false;
};

struct EditorContext {
        SelectionManager s_selectionManager{};
        //ProjectSession s_projectSession;

        WindowStates s_windowStates {};

        SceneManager &s_sceneManager;
        Window &s_window;
        InputSystem &s_input;
        Camera &s_camera;

        Util::EventBus &s_eventBus;

        EditorContext(SceneManager &sceneManager, Window &window, InputSystem &input, Camera &camera,
                      Util::EventBus &eventBus)
                : s_sceneManager(sceneManager), s_window(window), s_input(input), s_camera(camera),
                  s_eventBus(eventBus) {
        }
};
