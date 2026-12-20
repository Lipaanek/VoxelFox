#include "file_rename_popup.hpp"

#include <algorithm>
#include <string>

#include "../editor_context.hpp"
#include "../events/scene_events.hpp"
#include "../../core/scene/scene.hpp"
#include "../../nodes/node.hpp"
#include "editor/resources/editor_icons.hpp"

FileRenamePopup::FileRenamePopup(EditorContext &editorContext)
        : ModalPopup("Rename File###RenameFilePopup"),
          m_editorContext(editorContext) {
}

void FileRenamePopup::open() {
        const auto selectedFilePath = m_editorContext.s_selectionManager.selectedFilePath().value_or("");

        if (selectedFilePath.empty())
                return;

        m_nameBuffer.fill('\0');

        const std::string name = std::filesystem::path(selectedFilePath).filename().string();
        const std::size_t copySize = std::min(name.size(), m_nameBuffer.size() - 1);

        std::copy_n(name.data(), copySize, m_nameBuffer.data());
        requestOpen();
}

void FileRenamePopup::renderContents() {
        ImGui::SetNextItemWidth(280.0f);
        ImGui::InputText("Name", m_nameBuffer.data(), m_nameBuffer.size());

        if (ImGui::ImageButton("Rename", EditorIcons::getIconByName("check"), ImVec2 { 16, 16 })) {
                const auto selectedFilePath = m_editorContext.s_selectionManager.selectedFilePath().value_or("");

                if (!selectedFilePath.empty()) {
                        m_editorContext.s_eventBus.emit(
                                "editor.file.rename_request",
                                RenameFileRequested {
                                        selectedFilePath,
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
