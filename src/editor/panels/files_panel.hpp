#pragma once

#include <filesystem>
#include "panel.hpp"

class FilesPanel final : public Panel {
private:
        void drawFile(const std::filesystem::directory_entry &file);

public:
        FilesPanel();

protected:
        void renderPanel() override;
};
