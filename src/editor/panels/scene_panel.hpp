#pragma once

#include "panel.hpp"
#include "../popups/add_node_popup.hpp"
#include "../popups/rename_popup.hpp"

class EditorContext;
class Node;

class ScenePanel final : public Panel {
public:
        explicit ScenePanel(EditorContext &editorContext);

protected:
        void renderPanel() override;

private:
        EditorContext &m_editorContext;
        AddNodePopup m_addNodePopup;
        RenamePopup m_renamePopup;

        void drawNode(Node *node, Node *selectedNode, bool defaultOpen = false);
};
