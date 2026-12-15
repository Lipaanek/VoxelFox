#pragma once

#include <vector>

#include "gui_window.hpp"
#include "../services/import_manager_events.hpp"

struct EditorContext;

class ImportManagerWindow final : public GuiWindow {
private:
        struct PendingDrop {
                double x;
                double y;
                std::vector<std::filesystem::path> files;
        };

        EditorContext& m_editorContext;
        std::vector<PendingDrop> m_pendingDrops;
        ImportManagerViewState m_viewState;

public:
        explicit ImportManagerWindow(EditorContext& editorContext);
        ~ImportManagerWindow();

        void render(bool& isOpen) override;

protected:
        void renderWindow() override;
};
