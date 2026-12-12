#include "scene_panel.hpp"

#include <string>

#include "core/editor_ui/tree_view.hpp"
#include "core/scene/scene.hpp"
#include "editor/editor_context.hpp"
#include "editor/events/scene_events.hpp"
#include "editor/resources/editor_icons.hpp"

ScenePanel::ScenePanel(EditorContext& editorContext)
    : Panel("Scene"),
      m_editorContext(editorContext),
      m_renamePopup(editorContext) {}

void ScenePanel::renderPanel() {
    const auto* scene = m_editorContext.s_sceneManager.getCurrentScene();
    if (!scene || !scene->getRoot()) {
        ImGui::TextDisabled("No scene loaded");
    } else {
        Node* selectedNode = m_editorContext.s_selectionManager.selectedNode(*scene);
        drawNode(scene->getRoot(), selectedNode, true);
    }

    m_renamePopup.render();
}

void ScenePanel::drawNode(Node* node, Node* selectedNode, const bool defaultOpen) {
    if (!node)
        return;

    const std::string itemId = std::to_string(node->getInstanceId());
    const EditorUI::TreeView::Item item {
        .id = itemId,
        .label = node->getName().c_str(),
        .icon = EditorIcons::getIcon(node),
        .hasChildren = node->hasChildren(),
        .selected = node == selectedNode,
        .defaultOpen = defaultOpen,
        .onSelect = [this, node] {
            m_editorContext.s_selectionManager.select(node->getInstanceId());
        },
        .drawContextMenu = [this, node] {
            if (!ImGui::BeginPopupContextItem("##NodeContextMenu", ImGuiPopupFlags_MouseButtonRight)) {
                return;
            }

            ImGui::TextUnformatted(node->getName().c_str());
            ImGui::Separator();

            if (ImGui::MenuItem("Rename")) {
                m_editorContext.s_selectionManager.select(node->getInstanceId());
                m_renamePopup.open();
            }

            if (ImGui::MenuItem("Add Child")) {
                m_editorContext.s_selectionManager.select(node->getInstanceId());
                // TODO
            }

            if (ImGui::MenuItem("Delete")) {
                m_editorContext.s_eventBus.emit("editor.node.delete_request", DeleteNodeRequested { node->getInstanceId() });
            }

            ImGui::EndPopup();
        }
    };

    EditorUI::TreeView::draw(item, [this, node, selectedNode] {
        for (const auto& child : node->getChildren())
            drawNode(child.get(), selectedNode);
    });
}
