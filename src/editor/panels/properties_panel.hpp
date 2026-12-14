#pragma once

#include "panel.hpp"

class EditorContext;

class PropertiesPanel final : public Panel {
private:
        EditorContext &m_editorContext;

public:
        explicit PropertiesPanel(EditorContext &editorContext);

protected:
        void renderPanel() override;
};
