#pragma once

struct EditorContext;

class Service {
protected:
        EditorContext& m_editorContext;

public:
        explicit Service(EditorContext& editorContext)
                : m_editorContext(editorContext) {}

        virtual ~Service() = default;

        virtual void start() {}
        virtual void stop() {}
        virtual void process() {}
};
