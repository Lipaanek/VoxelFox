#pragma once

#include "panel.hpp"
#include "../popups/add_node_popup.hpp"
#include "../popups/node_rename_popup.hpp"
#include "editor/popups/file_rename_popup.hpp"

struct EditorContext;
class Node;

class ScenePanel final : public Panel {
private:
        EditorContext &m_editorContext;
        AddNodePopup m_addNodePopup;
        NodeRenamePopup m_nodeRenamePopup;

        void drawNode(Node *node, Node *selectedNode, bool defaultOpen = false);

public:
        explicit ScenePanel(EditorContext &editorContext);

protected:
        void renderPanel() override;
};
