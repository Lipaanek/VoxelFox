#pragma once

#include "gui_window.hpp"
#include "../editor_context.hpp"
#include "../../core/engine_global.hpp"

class ImportManagerWindow final : public GuiWindow {
private:
        EditorContext& m_editorContext;
        FilesDroppedEvent* m_filesDroppedEvent = nullptr;

public:
        explicit ImportManagerWindow(EditorContext& ctx);
        ~ImportManagerWindow();

protected:
        void renderWindow() override;
};
