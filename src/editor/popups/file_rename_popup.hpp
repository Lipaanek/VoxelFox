#pragma once

#include <array>

#include "modal_popup.hpp"

struct EditorContext;

class FileRenamePopup final : public ModalPopup {
private:
        EditorContext &m_editorContext;
        std::array<char, 4096> m_nameBuffer{};

public:
        explicit FileRenamePopup(EditorContext &editorContext);

        void open();

protected:
        void renderContents() override;
};
