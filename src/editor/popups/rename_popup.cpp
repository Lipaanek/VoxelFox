#include "rename_popup.hpp"

#include <algorithm>
#include <string>

#include "../editor_context.hpp"
#include "../events/scene_events.hpp"
#include "../../core/scene/scene.hpp"
#include "../../nodes/node.hpp"

RenamePopup::RenamePopup(EditorContext &editorContext)
        : ModalPopup("Rename Node###RenameNodePopup"),
          m_editorContext(editorContext) {
}

void RenamePopup::open() {
        Scene *scene = m_editorContext.s_sceneManager.getCurrentScene();
        Node *selectedNode = scene
                                     ? m_editorContext.s_selectionManager.selectedNode(*scene)
                                     : nullptr;
        if (!selectedNode)
                return;

        m_nameBuffer.fill('\0');
        const std::string &name = selectedNode->getName();
        const std::size_t copySize = std::min(name.size(), m_nameBuffer.size() - 1);
        std::copy_n(name.data(), copySize, m_nameBuffer.data());
        requestOpen();
}

void RenamePopup::renderContents() {
        ImGui::SetNextItemWidth(280.0f);
        ImGui::InputText("Name", m_nameBuffer.data(), m_nameBuffer.size());

        if (ImGui::Button("Rename")) {
                Scene *scene = m_editorContext.s_sceneManager.getCurrentScene();
                Node *selectedNode = scene
                                             ? m_editorContext.s_selectionManager.selectedNode(*scene)
                                             : nullptr;

                if (selectedNode) {
                        m_editorContext.s_eventBus.emit(
                                "editor.node.rename_request",
                                RenameNodeRequested{
                                        selectedNode->getInstanceId(),
                                        std::string(m_nameBuffer.data())
                                }
                        );
                }

                ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
                ImGui::CloseCurrentPopup();
}
