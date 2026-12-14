#pragma once
#include "editor/editor_context.hpp"

class EditorDockLayout {
private:
        EditorContext& m_editorContext;

public:
        explicit EditorDockLayout(EditorContext& ctx)
                : m_editorContext(ctx) {}

        void render() const;
};
