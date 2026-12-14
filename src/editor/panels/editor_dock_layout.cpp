#include "editor_dock_layout.hpp"

#include "imgui.h"
#include "imgui_internal.h"

void EditorDockLayout::render() const {
        const ImGuiViewport *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);

        constexpr ImGuiWindowFlags hostWindowFlags =
                        ImGuiWindowFlags_NoTitleBar
                        | ImGuiWindowFlags_NoCollapse
                        | ImGuiWindowFlags_NoResize
                        | ImGuiWindowFlags_NoMove
                        | ImGuiWindowFlags_NoDocking
                        | ImGuiWindowFlags_NoBringToFrontOnFocus
                        | ImGuiWindowFlags_NoNavFocus
                        | ImGuiWindowFlags_NoBackground;

        ImGui::Begin("##EditorDockSpaceHost", nullptr, hostWindowFlags);

        const ImGuiID dockSpaceId = ImGui::GetID("Engine DockSpace");
        const ImVec2 dockSpaceSize = ImGui::GetContentRegionAvail();

        if (ImGui::DockBuilderGetNode(dockSpaceId) == nullptr) {
                ImGui::DockBuilderAddNode(dockSpaceId, ImGuiDockNodeFlags_DockSpace);
                ImGui::DockBuilderSetNodeSize(dockSpaceId, dockSpaceSize);

                ImGuiID left = 0;
                ImGuiID main = dockSpaceId;
                ImGui::DockBuilderSplitNode(main, ImGuiDir_Left, 0.15f, &left, &main);

                ImGuiID scene = 0;
                ImGuiID files = 0;
                ImGui::DockBuilderSplitNode(left, ImGuiDir_Up, 0.50f, &scene, &files);

                ImGuiID properties = 0;
                ImGui::DockBuilderSplitNode(main, ImGuiDir_Right, 0.2f, &properties, &main);

                ImGui::DockBuilderDockWindow("Scene", scene);
                ImGui::DockBuilderDockWindow("Files", files);
                ImGui::DockBuilderDockWindow("Properties", properties);
                ImGui::DockBuilderFinish(dockSpaceId);
        }

        ImGui::DockSpace(
                dockSpaceId,
                dockSpaceSize,
                ImGuiDockNodeFlags_PassthruCentralNode
        );
        ImGui::End();
}
