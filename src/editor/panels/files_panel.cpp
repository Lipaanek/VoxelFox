#include "files_panel.hpp"

#include "core/project_settings.hpp"
#include "core/editor_ui/tree_view.hpp"
#include "core/file_system/file_system_filtering.hpp"
#include "core/util/util.hpp"
#include "editor/editor_context.hpp"
#include "editor/events/scene_events.hpp"
#include "editor/resources/editor_icons.hpp"
#include "editor/widgets/drop_file_widget.hpp"

FilesPanel::FilesPanel(EditorContext& editorContext)
        : Panel("Files"), m_editorContext(editorContext), m_fileRenamePopup(editorContext) {
}

void FilesPanel::drawFile(const std::filesystem::directory_entry& file) {
        const std::string itemId = file.path().string();
        const std::string label = file.path().filename().string();

        TextureID iconID = 0;
        if (FileFiltering::hasExtension(file.path(), ".lua"))
                iconID = EditorIcons::getIconByName("script_file");
        else if (Util::isDirectory(file.path()))
                iconID = EditorIcons::getIconByName("dir");
        else
                iconID = EditorIcons::getIconByName("file");

        EditorUI::TreeView::Item item {
                .id = itemId,
                .label = label.c_str(),
                .icon = ImTextureRef {iconID},
                .hasChildren = Util::hasChildren(file.path()),
                .selected = false,
                .defaultOpen = false,
                .onSelect = [this, file]() -> void {
                        m_editorContext.s_selectionManager.select(file.path().string());
                },
                .drawContextMenu = [file, this]() -> void {
                        if (!ImGui::BeginPopupContextItem("##FileContextMenu", ImGuiPopupFlags_MouseButtonRight)) {
                                return;
                        }

                        if (ImGui::MenuItem("Delete")) {
                                m_editorContext.s_eventBus.emit("editor.file.delete_request",
                                        DeleteFileRequested { file.path().string() });
                        }
                        if (ImGui::MenuItem("Rename")) {
                                m_fileRenamePopup.open();
                        }

                        ImGui::EndPopup();
                },
                .drawTrailingWidget = {},
                .drawDragDropSource = {}
        };

        if (file.is_regular_file()) {
                item.drawDragDropSource = [file]() -> void {
                        const std::string path = file.path().string();
                        const std::string filename = file.path().filename().string();
                        ImGui::SetDragDropPayload(
                                DropFileWidget::PayloadType.data(),
                                path.c_str(),
                                path.size() + 1
                        );
                        ImGui::TextUnformatted(filename.c_str());
                };
        }

        EditorUI::TreeView::draw(item, [this, &file]() -> void {
                if (!file.is_directory())
                        return;

                for (const auto& entry : std::filesystem::directory_iterator(file.path())) {
                        if (!FileFiltering::isExcluded(entry.path()))
                                drawFile(entry);
                }
        });
}

void FilesPanel::renderPanel() {
        const auto pPath = ProjectSettings::get<std::string>("runtime/project.path");
        if (!pPath || pPath->empty()) {
                Util::Log::warning("Files panel requires an active project root");
                return;
        }

        const std::filesystem::path projectRoot(*pPath);
        if (!std::filesystem::is_directory(projectRoot)) {
                Util::Log::warning("Files panel project root is not a directory: " + projectRoot.string());
                return;
        }

        for (const auto& entry : std::filesystem::directory_iterator(projectRoot)) {
                if (!FileFiltering::isExcluded(entry.path()))
                        drawFile(entry);
        }

        m_fileRenamePopup.render();
}