#pragma once

#include "panel.hpp"

class EditorContext;

class PropertiesPanel final : public Panel {
public:
        explicit PropertiesPanel(EditorContext &editorContext);

protected:
        void renderPanel() override;

private:
        EditorContext &m_editorContext;
};
