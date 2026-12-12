#include "editor_command_dispatcher.hpp"

#include <memory>
#include <type_traits>
#include <utility>
#include <variant>

#include "../editor_context.hpp"
#include "../../core/util/event_bus.hpp"
#include "../../core/util/util.hpp"

EditorCommandDispatcher::EditorCommandDispatcher(EditorContext& ctx)
    : m_editorCtx(ctx) {

    m_editorCtx.s_eventBus.subscribe<DeleteNodeRequested>(
        "editor.node.delete_request",
        [this](const DeleteNodeRequested& request) {
            m_pendingCommands.emplace_back(DeleteNodeCommand { .id = request.nodeId });
        },
        this
    );

    m_editorCtx.s_eventBus.subscribe<RenameNodeRequested>(
        "editor.node.rename_request",
        [this](const RenameNodeRequested& request) {
            m_pendingCommands.emplace_back(RenameNodeCommand {
                .id = request.nodeId,
                .name = request.name
            });
        },
        this
    );
}

EditorCommandDispatcher::~EditorCommandDispatcher() {
    m_editorCtx.s_eventBus.unsubscribeOwner(this);
}

void EditorCommandDispatcher::processCommands() {
    Scene* scene = m_editorCtx.s_sceneManager.getCurrentScene();
    if (!scene)
        return;

    std::vector<PendingCommand> pending;
    pending.swap(m_pendingCommands);

    for (const PendingCommand& command : pending) {
        std::visit([scene](const auto& cmd) {
            using T = std::decay_t<decltype(cmd)>;

            if constexpr (std::is_same_v<T, DeleteNodeCommand>) {
                const Node* node = scene->findNode(cmd.id);
                if (!node)
                    return;

                if (node == scene->getRoot()) {
                    Util::Log::warning("Cannot delete the scene root");
                    return;
                }

                if (Node* parent = node->getParent())
                    parent->removeChild(node);
            } else if constexpr (std::is_same_v<T, RenameNodeCommand>) {
                if (Node* node = scene->findNode(cmd.id)) {
                    node->setName(cmd.name);
                } else {
                    Util::Log::warning("Cannot rename node: it no longer exists");
                }
            }
        }, command);
    }
}
