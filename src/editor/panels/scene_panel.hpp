#pragma once

#include "panel.hpp"

class EditorContext;
class Node;

class ScenePanel final : public Panel {
public:
    explicit ScenePanel(EditorContext& editorContext);

protected:
    void renderPanel() override;

private:
    EditorContext& m_editorContext;

    void drawNode(Node* node, Node* selectedNode, bool defaultOpen = false);
};
