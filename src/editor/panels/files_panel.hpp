#pragma once

#include <filesystem>
#include <utility>
#include "panel.hpp"
#include "core/util/event.hpp"
#include "editor/popups/file_rename_popup.hpp"

struct EditorContext;

class FilesPanel final : public Panel {
private:
        EditorContext &m_editorContext;
        FileRenamePopup m_fileRenamePopup;

        void drawFile(const std::filesystem::directory_entry &file);

public:
        explicit FilesPanel(EditorContext &editorContext);

protected:
        void renderPanel() override;
};
