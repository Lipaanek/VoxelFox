#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "gui_window.hpp"
#include "../../core/engine_global.hpp"

struct ImportFileFilter {
        std::string s_label;
        std::vector<std::string> s_extensions;
        bool s_required = false;
        bool s_multiple = false;
};

struct ImportFormatFilter {
        std::string s_name;
        ImportFileFilter s_source;
        std::vector<ImportFileFilter> s_dependencies;
};

class ImportManagerWindow final : public GuiWindow {
private:
        struct PendingDrop {
                double x;
                double y;
                std::vector<std::filesystem::path> files;
        };

        std::vector<PendingDrop> m_pendingDrops;
        std::vector<std::filesystem::path> m_droppedFiles;
        std::vector<ImportFormatFilter> m_importFormats;

public:
        ImportManagerWindow();
        ~ImportManagerWindow();

        void render(bool& isOpen) override;

protected:
        void renderWindow() override;
};
