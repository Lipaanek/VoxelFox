#pragma once

#include "modal_popup.hpp"
#include "../node_type.hpp"

struct EditorContext;

class AddNodePopup final : public ModalPopup {
private:
        EditorContext &m_editorContext;
        SceneNodeType m_selectedNodeType = SceneNodeType::Node3D;
        bool m_resetTreeStateOnOpen = false;

        void drawNodeType(SceneNodeType nodeType);

public:
        explicit AddNodePopup(EditorContext &editorContext);

        void open();

protected:
        void renderContents() override;
};
