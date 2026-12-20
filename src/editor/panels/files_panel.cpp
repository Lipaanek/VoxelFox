#include "files_panel.hpp"

#include "core/project_settings.hpp"
#include "core/editor_ui/tree_view.hpp"
#include "core/file_system/file_system_filtering.hpp"
#include "core/util/util.hpp"

namespace {
        bool hasVisibleChildren(const std::filesystem::path &dir) {
                if (!std::filesystem::is_directory(dir))
                        return false;

                for (const auto& entry : std::filesystem::directory_iterator(dir)) {
                        if (!FileFiltering::isExcluded(entry.path()))
                                return true;
                }

                return false;
        }
}

FilesPanel::FilesPanel()
        : Panel("Files") {
}

void FilesPanel::drawFile(const std::filesystem::directory_entry& file) {
        const std::string itemId = file.path().string();
        const std::string label = file.path().filename().string();

        const EditorUI::TreeView::Item item {
                .id = itemId,
                .label = label.c_str(),
                .icon = ImTextureRef{},
                .hasChildren = hasVisibleChildren(file.path()),
                .selected = false,
                .defaultOpen = true,
                .onSelect = [] {
                        Util::Log::log("File selected");
                },
                .drawContextMenu = [file] {
                        if (!ImGui::BeginPopupContextItem("##FileContextMenu", ImGuiPopupFlags_MouseButtonRight)) {
                                return;
                        }

                        ImGui::MenuItem("Delete");

                        ImGui::EndPopup();
                }
        };

        EditorUI::TreeView::draw(item, [this, &file] {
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
}