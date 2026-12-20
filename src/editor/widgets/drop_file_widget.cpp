#include "drop_file_widget.hpp"

#include <algorithm>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

#include "core/file_system/file_system_filtering.hpp"
#include "imgui.h"

DropFileWidget::DropFileWidget(std::vector<std::string> allowedExtensions)
        : m_allowedExtensions(std::move(allowedExtensions)) {
}

void DropFileWidget::render() {
        const std::string label = this->m_droppedPath ? this->m_droppedPath->filename().string() : "Drop a file here";

        ImGui::Button(label.c_str(), ImVec2(-FLT_MIN, 100.0));
        if (!ImGui::BeginDragDropTarget())
                return;

        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(this->PayloadType.data());
                payload && payload->IsDelivery() && payload->Data && payload->DataSize > 0) {
                std::string droppedPath(
                        static_cast<const char*>(payload->Data),
                        static_cast<std::size_t>(payload->DataSize)
                );
                if (!droppedPath.empty() && droppedPath.back() == '\0')
                        droppedPath.pop_back();

                if (!droppedPath.empty()) {
                        const Path path(droppedPath);
                        std::error_code error;
                        if (std::filesystem::is_regular_file(path, error)
                                && !error
                                && this->acceptsExtension(path)) {
                                this->m_droppedPath = path;
                        }
                }
        }

        ImGui::EndDragDropTarget();
}

const std::optional<Path>& DropFileWidget::droppedPath() const noexcept {
        return this->m_droppedPath;
}

void DropFileWidget::clearDroppedPath() noexcept {
        this->m_droppedPath.reset();
}

bool DropFileWidget::acceptsExtension(const Path& path) const {
        return this->m_allowedExtensions.empty()
                || std::ranges::any_of(this->m_allowedExtensions, [&path](const std::string& extension) {
                        return FileFiltering::hasExtension(path, extension);
                });
}
