#pragma once

#include <vector>
#include "../events/scene_events.hpp"


struct EditorContext;

class Scene;

class EditorCommandDispatcher {
private:
        EditorContext &m_editorCtx;
        std::vector<PendingCommand> m_pendingCommands{};

public:
        explicit EditorCommandDispatcher(EditorContext &ctx);

        ~EditorCommandDispatcher();

        void processCommands();
};
