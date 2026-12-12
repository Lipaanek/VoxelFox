#pragma once

#include "panel.hpp"

class ScenePanel final : public Panel {
public:
    ScenePanel();

protected:
    void renderPanel() override;
};
