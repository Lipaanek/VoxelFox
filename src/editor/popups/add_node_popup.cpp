#include "add_node_popup.hpp"

#include "../editor_context.hpp"
#include "../events/scene_events.hpp"
#include "../resources/editor_icons.hpp"
#include "../../core/scene/scene.hpp"
#include "../../nodes/node.hpp"

namespace {
        bool hasChildren(const SceneNodeType nodeType) {
                for (const SceneNodeTypeInfo &info: getSceneNodeTypes()) {
                        if (info.parent == nodeType)
                                return true;
                }

                return false;
        }
}

AddNodePopup::AddNodePopup(EditorContext &editorContext)
        : ModalPopup("Add Node###AddNodePopup"),
          m_editorContext(editorContext) {
}

void AddNodePopup::open() {
        const auto *scene = m_editorContext.s_sceneManager.getCurrentScene();
        if (!scene || !scene->getRoot())
                return;

        requestOpen();
}

void AddNodePopup::drawNodeType(const SceneNodeType nodeType) {
        const SceneNodeTypeInfo *info = findSceneNodeTypeInfo(nodeType);
        if (!info)
                return;

        ImGui::PushID(static_cast<int>(nodeType));

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;
        if (hasChildren(nodeType)) {
                flags |= ImGuiTreeNodeFlags_DefaultOpen;
        } else {
                flags |= ImGuiTreeNodeFlags_Leaf;
        }

        const bool opened = ImGui::TreeNodeEx("##nodeType", flags);

        ImGui::SameLine();
        constexpr float iconSize = 16.0f;
        constexpr float rowHeight = 20.0f;

        ImGui::Image(EditorIcons::getIconByNodeType(nodeType), ImVec2(iconSize, iconSize));

        if (ImGui::IsItemClicked())
                m_selectedNodeType = nodeType;

        ImGui::SameLine();

        const bool selected = m_selectedNodeType == nodeType;

        if (ImGui::Selectable(info->name.data(), selected, ImGuiSelectableFlags_None, ImVec2(0.0f, rowHeight))) {
                const auto *scene = m_editorContext.s_sceneManager.getCurrentScene();

                const auto *parent = scene
                                             ? m_editorContext.s_selectionManager.selectedNode(*scene)
                                             : nullptr;

                if (!parent && scene)
                        parent = scene->getRoot();

                if (parent) {
                        m_editorContext.s_eventBus.emit(
                                "editor.node.create_request",
                                CreateNodeRequested{
                                        parent->getInstanceId(),
                                        nodeType
                                }
                        );

                        ImGui::CloseCurrentPopup();
                }
        }

        if (opened) {
                for (const SceneNodeTypeInfo &child: getSceneNodeTypes()) {
                        if (child.parent == nodeType)
                                drawNodeType(child.type);
                }

                ImGui::TreePop();
        }

        ImGui::PopID();
}

void AddNodePopup::renderContents() {
        drawNodeType(SceneNodeType::Node);

        ImGui::Separator();
        if (ImGui::Button("Create")) {
                const auto *scene = m_editorContext.s_sceneManager.getCurrentScene();
                const auto *parent = scene
                                             ? m_editorContext.s_selectionManager.selectedNode(*scene)
                                             : nullptr;

                if (!parent && scene)
                        parent = scene->getRoot();

                if (parent) {
                        m_editorContext.s_eventBus.emit(
                                "editor.node.create_request",
                                CreateNodeRequested{parent->getInstanceId(), m_selectedNodeType}
                        );
                }

                ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();
        if (ImGui::ImageButton("Cancel", EditorIcons::getIconByName("cancel"), ImVec2 { 16, 16 }))
                ImGui::CloseCurrentPopup();
}
