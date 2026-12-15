#pragma once

#include <memory>
#include <vector>

#include "core/scripting/lua_script.hpp"
#include "editor_context.hpp"
#include "bars/menu_bar.hpp"
#include "commands/editor_command_dispatcher.hpp"
#include "core/scene/environment.hpp"
#include "panels/editor_dock_layout.hpp"
#include "panels/panel.hpp"
#include "services/service.hpp"
#include "windows/import_manager_window.hpp"

class EditorApplication : public Environment {
private:
        std::vector<std::unique_ptr<Panel> > m_panels {};
        std::vector<std::unique_ptr<LuaScript> > m_editorScripts {};

        UIRenderer m_uiRenderer;
        EditorContext m_editorContext;

        EditorCommandDispatcher m_editorCommandDispatcher;
        ImportManagerWindow m_importManagerWindow;

        MenuBar m_menuBar;

        std::vector<std::unique_ptr<Service>> m_services {};

        // Panels
        EditorDockLayout m_dockLayout;

public:
        EditorApplication(
                SceneManager &sceneManager,
                Window &window,
                InputSystem &inputSystem,
                Camera &camera
        );

        void update(float dt) override;

        void render() override;
};
