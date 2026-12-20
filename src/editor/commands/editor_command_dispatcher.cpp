#include "editor_command_dispatcher.hpp"

#include <format>
#include <memory>
#include <type_traits>
#include <utility>
#include <variant>

#include "../editor_context.hpp"
#include "../node_type.hpp"
#include "../../core/util/event_bus.hpp"
#include "../../core/util/util.hpp"
#include "../../nodes/node.hpp"
#include "editor/panels/files_panel.hpp"

EditorCommandDispatcher::EditorCommandDispatcher(EditorContext &ctx)
        : m_editorCtx(ctx) {
        m_editorCtx.s_eventBus.subscribe<DeleteNodeRequested>(
                "editor.node.delete_request",
                [this](const DeleteNodeRequested &request) {
                        m_pendingCommands.emplace_back(DeleteNodeCommand{.s_id = request.s_nodeId});
                },
                this
        );

        m_editorCtx.s_eventBus.subscribe<RenameNodeRequested>(
                "editor.node.rename_request",
                [this](const RenameNodeRequested &request) {
                        m_pendingCommands.emplace_back(RenameNodeCommand{
                                .s_id = request.s_nodeId,
                                .s_name = request.s_name
                        });
                },
                this
        );

        m_editorCtx.s_eventBus.subscribe<CreateNodeRequested>(
                "editor.node.create_request",
                [this](const CreateNodeRequested &request) {
                        m_pendingCommands.emplace_back(CreateNodeCommand{
                                .s_parentId = request.s_parentId,
                                .s_nodeType = request.s_nodeType
                        });
                },
                this
        );

        m_editorCtx.s_eventBus.subscribe<DeleteFileRequested>(
                "editor.file.delete_request",
                [this](const DeleteFileRequested &request) {
                        m_pendingCommands.emplace_back(DeleteFileCommand{
                                .s_path = request.s_path
                        });
                }, this
        );

        m_editorCtx.s_eventBus.subscribe<RenameFileRequested>(
                "editor.file.rename_request",
                [this](const RenameFileRequested &request) {
                        m_pendingCommands.emplace_back(RenameFileCommand{
                                .s_path = request.s_filePath,
                                .s_newName = request.s_name
                        });
                },
                this
        );
}

EditorCommandDispatcher::~EditorCommandDispatcher() {
        m_editorCtx.s_eventBus.unsubscribeOwner(this);
}

void EditorCommandDispatcher::processCommands() {
        Scene *scene = m_editorCtx.s_sceneManager.getCurrentScene();
        if (!scene)
                return;

        std::vector<PendingCommand> pending;
        pending.swap(m_pendingCommands);

        for (const PendingCommand &command: pending) {
                std::visit([scene, this]<typename T0>(const T0 &cmd) {
                        using T = std::decay_t<T0>;

                        if constexpr (std::is_same_v<T, DeleteNodeCommand>) {
                                const Node *node = scene->findNode(cmd.s_id);
                                if (!node)
                                        return;

                                if (node == scene->getRoot()) {
                                        Util::Log::warning("Cannot delete the scene root");
                                        return;
                                }

                                if (Node *parent = node->getParent())
                                        parent->removeChild(node);
                        } else if constexpr (std::is_same_v<T, RenameNodeCommand>) {
                                if (Node *node = scene->findNode(cmd.s_id)) {
                                        node->setName(cmd.s_name);
                                } else {
                                        Util::Log::warning("Cannot rename node: it no longer exists");
                                }
                        } else if constexpr (std::is_same_v<T, CreateNodeCommand>) {
                                Node *parent = scene->findNode(cmd.s_parentId);
                                if (!parent) {
                                        Util::Log::warning("Cannot create node: parent no longer exists");
                                        return;
                                }

                                std::unique_ptr<Node> node = createSceneNode(cmd.s_nodeType);
                                if (!node) {
                                        Util::Log::warning("Cannot create node: unsupported node type");
                                        return;
                                }

                                const std::int64_t createdNodeId = node->getInstanceId();
                                parent->addChild(std::move(node));
                                m_editorCtx.s_selectionManager.select(createdNodeId);

                                Util::Log::log("Node was added to a scene");
                                m_editorCtx.s_sceneManager.getCurrentScene()->printTree();
                        } else if constexpr (std::is_same_v<T, DeleteFileCommand>) {
                                std::filesystem::remove_all(std::filesystem::path{cmd.s_path});

                                Util::Log::log(std::format("Deleted file from project root: {}", cmd.s_path));
                        } else if constexpr (std::is_same_v<T, RenameFileCommand>) {
                                const std::filesystem::path oldPath(cmd.s_path);
                                const std::filesystem::path newPath = oldPath.parent_path() / cmd.s_newName;

                                std::error_code ec;
                                std::filesystem::rename(oldPath, newPath, ec);

                                if (ec) {
                                        Util::Log::warning(
                                                std::format("Failed to rename file: {}", ec.message())
                                        );
                                        return;
                                }

                                Util::Log::log(
                                        std::format("Renamed file to: {}", newPath.string())
                                );
                        }
                }, command);
        }
}
