#pragma once

#include "panel.hpp"

class FilesPanel final : public Panel {
public:
        FilesPanel();

protected:
        void renderPanel() override;
};
