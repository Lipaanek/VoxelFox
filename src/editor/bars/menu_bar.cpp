#include "menu_bar.hpp"

void MenuBar::renderMenuBar() const {
        if (ImGui::BeginMenu("File")) {
                ImGui::MenuItem("Save Project", "CTRL+S", &m_editorContext.s_windowStates.s_saveProject);
                ImGui::MenuItem("Import Assets", nullptr, &m_editorContext.s_windowStates.s_showImportManager);

                ImGui::EndMenu();
        }
}
