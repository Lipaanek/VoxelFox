#pragma once

#include <filesystem>
#include <vector>

#include "gui_window.hpp"
#include "../../core/engine_global.hpp"

class ImportManagerWindow final : public GuiWindow {
private:
        struct PendingDrop {
                double x;
                double y;
                std::vector<std::filesystem::path> files;
        };

        std::vector<PendingDrop> m_pendingDrops;
        std::vector<std::filesystem::path> m_droppedFiles;

public:
        ImportManagerWindow();
        ~ImportManagerWindow();

        void render(bool& isOpen) override;

protected:
        void renderWindow() override;
};
