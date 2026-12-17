#include "menu_bar.hpp"

void MenuBar::renderMenuBar() const {
        if (ImGui::BeginMenu("Scene")) {
                ImGui::MenuItem("New Scene", "CTRL+N");
                ImGui::MenuItem("Open Scene", "CTRL+O", &m_editorContext.s_windowStates.s_openScene);
                ImGui::MenuItem("Save Scene", "CTRL+S", &m_editorContext.s_windowStates.s_saveScene);
                ImGui::MenuItem("Save Scene As", "CTRL+SHIFT+S", &m_editorContext.s_windowStates.s_saveSceneAs);

                ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Project")) {
                ImGui::MenuItem("Save Project", nullptr, &m_editorContext.s_windowStates.s_saveProject);

                ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Window")) {
                ImGui::MenuItem("Import Manager", "CTRL+I", &m_editorContext.s_windowStates.s_showImportManager);

                ImGui::EndMenu();
        }
}
