#pragma once

#include <algorithm>
#include <functional>
#include <string_view>

#include "imgui.h"

namespace EditorUI::TreeView {
        struct Item {
                std::string_view id;
                const char *label;
                ImTextureRef icon;
                bool hasChildren;
                bool selected;
                bool defaultOpen = false;
                float trailingWidth = 0.0f;
                std::function<void()> onSelect;
                std::function<void()> drawContextMenu;
                std::function<void()> drawTrailingWidget;
                std::function<void()> drawDragDropSource;
        };

        template<typename DrawChildren>
        void draw(
                const Item &item,
                DrawChildren &&drawChildren
        ) {
                ImGui::PushID(item.id.data(), item.id.data() + item.id.size());

                ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;
                if (!item.hasChildren)
                        flags |= ImGuiTreeNodeFlags_Leaf;
                if (item.defaultOpen)
                        flags |= ImGuiTreeNodeFlags_DefaultOpen;

                const bool opened = ImGui::TreeNodeEx("##tree", flags);

                ImGui::SameLine();
                constexpr float iconSize = 16.0f;
                constexpr float rowHeight = 20.0f;
                ImGui::Image(item.icon, ImVec2(iconSize, iconSize));
                if (ImGui::IsItemClicked() && item.onSelect)
                        item.onSelect();

                ImGui::SameLine();
                const float rightEdge = ImGui::GetWindowContentRegionMax().x;
                const float textStartX = ImGui::GetCursorPosX();
                const float trailingSpacing = item.trailingWidth > 0.0f ? 4.0f : 0.0f;
                const float textWidth = std::max(
                        0.0f,
                        rightEdge - textStartX - item.trailingWidth - trailingSpacing
                );

                const bool clicked = ImGui::Selectable(
                        item.label,
                        item.selected,
                        ImGuiSelectableFlags_None,
                        ImVec2(textWidth, rowHeight)
                );
                if ((clicked || ImGui::IsItemClicked(ImGuiMouseButton_Right)) && item.onSelect)
                        item.onSelect();

                if (item.drawDragDropSource && ImGui::BeginDragDropSource()) {
                        item.drawDragDropSource();
                        ImGui::EndDragDropSource();
                }

                if (item.drawContextMenu)
                        item.drawContextMenu();

                if (item.trailingWidth > 0.0f && item.drawTrailingWidget) {
                        ImGui::SameLine();
                        ImGui::SetCursorPosX(rightEdge - item.trailingWidth);
                        item.drawTrailingWidget();
                }

                if (opened) {
                        drawChildren();
                        ImGui::TreePop();
                }

                ImGui::PopID();
        }
}
