#pragma once
#include "../editor_context.hpp"
#include "../../../thirdparty/imgui/imgui.h"

class MenuBar {
private:
        EditorContext& m_editorContext;

        void renderMenuBar() const;

public:
        explicit MenuBar(EditorContext& ctx)
                : m_editorContext(ctx) {}

        void render() const {
                if (ImGui::BeginMainMenuBar()) {
                        renderMenuBar();

                        ImGui::EndMainMenuBar();
                }
        }
};
