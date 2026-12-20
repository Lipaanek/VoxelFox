#include "scene_panel.hpp"

#include <string>

#include "core/editor_ui/tree_view.hpp"
#include "core/scene/scene.hpp"
#include "editor/editor_context.hpp"
#include "editor/events/scene_events.hpp"
#include "editor/resources/editor_icons.hpp"

namespace {
        bool isAncestorOf(const Node *potentialAncestor, const Node *node) {
                const Node *parent = node ? node->getParent() : nullptr;

                while (parent) {
                        if (parent == potentialAncestor)
                                return true;

                        parent = parent->getParent();
                }

                return false;
        }
}

ScenePanel::ScenePanel(EditorContext &editorContext)
        : Panel("Scene"),
          m_editorContext(editorContext),
          m_addNodePopup(editorContext),
          m_nodeRenamePopup(editorContext) {
}

void ScenePanel::renderPanel() {
        const auto *scene = m_editorContext.s_sceneManager.getCurrentScene();
        const bool canAddNode = scene && scene->getRoot();

        if (!canAddNode)
                ImGui::BeginDisabled();

        if (ImGui::ImageButton("AddNodeToRoot", EditorIcons::getIconByName("add"), ImVec2 { 16, 16 }))
                m_addNodePopup.open();

        if (!canAddNode)
                ImGui::EndDisabled();

        if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Add node");

        ImGui::Separator();

        if (!canAddNode) {
                ImGui::TextDisabled("No scene loaded");
        } else {
                Node *selectedNode = m_editorContext.s_selectionManager.selectedNode(*scene);
                drawNode(scene->getRoot(), selectedNode, true);
        }

        m_addNodePopup.render();
        m_nodeRenamePopup.render();
}

void ScenePanel::drawNode(Node *node, Node *selectedNode, const bool defaultOpen) {
        if (!node)
                return;

        const std::string itemId = std::to_string(node->getInstanceId());
        const EditorUI::TreeView::Item item{
                .id = itemId,
                .label = node->getName().c_str(),
                .icon = EditorIcons::getIconByNode(node),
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
                                m_nodeRenamePopup.open();
                        }

                        if (ImGui::MenuItem("Add Child")) {
                                m_editorContext.s_selectionManager.select(node->getInstanceId());
                                m_addNodePopup.open();
                        }

                        if (ImGui::MenuItem("Delete")) {
                                m_editorContext.s_eventBus.emit("editor.node.delete_request",
                                                                DeleteNodeRequested{node->getInstanceId()});
                        }

                        ImGui::EndPopup();
                }
        };

        if (isAncestorOf(node, selectedNode))
                ImGui::SetNextItemOpen(true, ImGuiCond_Always);

        EditorUI::TreeView::draw(item, [this, node, selectedNode] {
                for (const auto &child: node->getChildren())
                        drawNode(child.get(), selectedNode);
        });
}
