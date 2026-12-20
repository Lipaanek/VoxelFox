#include "node_rename_popup.hpp"

#include <algorithm>
#include <string>

#include "../editor_context.hpp"
#include "../events/scene_events.hpp"
#include "../../core/scene/scene.hpp"
#include "../../nodes/node.hpp"
#include "editor/resources/editor_icons.hpp"

NodeRenamePopup::NodeRenamePopup(EditorContext &editorContext)
        : ModalPopup("Rename Node###RenameNodePopup"),
          m_editorContext(editorContext) {
}

void NodeRenamePopup::open() {
        const auto* scene = m_editorContext.s_sceneManager.getCurrentScene();
        const auto* selectedNode = scene ? m_editorContext.s_selectionManager.selectedNode(*scene) : nullptr;

        if (!selectedNode)
                return;

        m_nameBuffer.fill('\0');

        const std::string &name = selectedNode->getName();
        const std::size_t copySize = std::min(name.size(), m_nameBuffer.size() - 1);

        std::copy_n(name.data(), copySize, m_nameBuffer.data());
        requestOpen();
}

void NodeRenamePopup::renderContents() {
        ImGui::SetNextItemWidth(280.0f);
        ImGui::InputText("Name", m_nameBuffer.data(), m_nameBuffer.size());

        if (ImGui::ImageButton("Rename", EditorIcons::getIconByName("check"), ImVec2 { 16, 16 })) {
                const auto* scene = m_editorContext.s_sceneManager.getCurrentScene();
                const auto* selectedNode = scene ? m_editorContext.s_selectionManager.selectedNode(*scene) : nullptr;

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

        if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Rename");

        ImGui::SameLine();
        if (ImGui::ImageButton("Cancel", EditorIcons::getIconByName("cancel"), ImVec2 { 16, 16 }))
                ImGui::CloseCurrentPopup();

        if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Cancel");
}
