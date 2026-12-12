#pragma once
#include <memory>
#include <vector>

#include "core/scripting/lua_script.hpp"
#include "editor_context.hpp"
#include "core/scene/environment.hpp"
#include "panels/panel.hpp"

class EditorApplication : public Environment {
private:
    std::vector<std::unique_ptr<Panel>> m_panels {};
    std::vector<std::unique_ptr<LuaScript>> m_editorScripts {};

    EditorContext m_editorContext;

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
