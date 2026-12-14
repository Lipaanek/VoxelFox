#include "import_manager_window.hpp"

#include <cstddef>
#include <string>

ImportManagerWindow::ImportManagerWindow() : GuiWindow("Import Manager", ImGuiWindowFlags_NoDocking) {
        i_engineEventBus.subscribe<FilesDroppedEvent>("engine.input.files_dropped", [this](const FilesDroppedEvent& event) {
                m_pendingDrops.push_back(PendingDrop { event.s_x, event.s_y, event.s_files });
        }, this);
}

ImportManagerWindow::~ImportManagerWindow() {
        i_engineEventBus.unsubscribeOwner(this);
}

void ImportManagerWindow::render(bool& isOpen) {
        if (!isOpen) {
                m_pendingDrops.clear();
                return;
        }

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(
                ImVec2(
                        viewport->WorkPos.x + viewport->WorkSize.x * 0.56f,
                        viewport->WorkPos.y + viewport->WorkSize.y * 0.08f
                ),
                ImGuiCond_FirstUseEver
        );
        ImGui::SetNextWindowSize(ImVec2(420.0f, 340.0f), ImGuiCond_FirstUseEver);
        GuiWindow::render(isOpen);
}

void ImportManagerWindow::renderWindow() {
        ImGui::TextDisabled("Drop files here to display their paths.");

        const float dropTargetWidth = ImGui::GetContentRegionAvail().x;
        const ImVec2 dropTargetSize(dropTargetWidth, 112.0f);
        ImGui::InvisibleButton("##file_drop_target", dropTargetSize);

        const bool hovered = ImGui::IsItemHovered();
        const ImVec2 targetMin = ImGui::GetItemRectMin();
        const ImVec2 targetMax = ImGui::GetItemRectMax();
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(
                targetMin,
                targetMax,
                ImGui::GetColorU32(hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg),
                8.0f
        );
        drawList->AddRect(
                targetMin,
                targetMax,
                ImGui::GetColorU32(hovered ? ImGuiCol_CheckMark : ImGuiCol_Border),
                8.0f
        );

        const char* title = "Drop files here";
        const char* subtitle = "Their paths will appear below";
        const ImVec2 titleSize = ImGui::CalcTextSize(title);
        const ImVec2 subtitleSize = ImGui::CalcTextSize(subtitle);
        const float centerY = targetMin.y + dropTargetSize.y * 0.5f;
        drawList->AddText(
                ImVec2(targetMin.x + (dropTargetSize.x - titleSize.x) * 0.5f, centerY - titleSize.y),
                ImGui::GetColorU32(ImGuiCol_Text),
                title
        );
        drawList->AddText(
                ImVec2(targetMin.x + (dropTargetSize.x - subtitleSize.x) * 0.5f, centerY + 2.0f),
                ImGui::GetColorU32(ImGuiCol_TextDisabled),
                subtitle
        );

        const ImVec2 viewportPos = ImGui::GetMainViewport()->Pos;
        for (const PendingDrop& drop : m_pendingDrops) {
                const ImVec2 dropPosition(
                        viewportPos.x + static_cast<float>(drop.x),
                        viewportPos.y + static_cast<float>(drop.y)
                );
                if (dropPosition.x < targetMin.x || dropPosition.x > targetMax.x
                    || dropPosition.y < targetMin.y || dropPosition.y > targetMax.y)
                        continue;

                m_droppedFiles.insert(m_droppedFiles.end(), drop.files.begin(), drop.files.end());
        }
        m_pendingDrops.clear();

        ImGui::Separator();
        if (m_droppedFiles.empty()) {
                ImGui::TextDisabled("No files dropped yet.");
                return;
        }

        ImGui::Text("Dropped files (%zu)", m_droppedFiles.size());
        ImGui::SameLine();
        if (ImGui::SmallButton("Clear"))
                m_droppedFiles.clear();

        if (ImGui::BeginChild("##dropped_files", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders)) {
                for (std::size_t i = 0; i < m_droppedFiles.size(); ++i) {
                        ImGui::PushID(static_cast<int>(i));
                        const std::string path = m_droppedFiles[i].string();
                        ImGui::TextWrapped("%s", path.c_str());
                        ImGui::PopID();
                }
        }
        ImGui::EndChild();
}
