#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <variant>

#include "../../core/util/event_bus.hpp"
#include "../node_type.hpp"

struct DeleteNodeRequested final : Util::Event {
        explicit DeleteNodeRequested(const std::int64_t id) : nodeId(id) {
        }

        std::int64_t nodeId;
};

struct RenameNodeRequested final : Util::Event {
        explicit RenameNodeRequested(const std::int64_t id, std::string newName)
                : nodeId(id), name(std::move(newName)) {
        }

        std::int64_t nodeId;
        std::string name;
};

struct CreateNodeRequested final : Util::Event {
        explicit CreateNodeRequested(const std::int64_t parentNodeId, const SceneNodeType type)
                : parentId(parentNodeId), nodeType(type) {
        }

        std::int64_t parentId;
        SceneNodeType nodeType;
};

struct DeleteFileRequested : Util::Event {
        explicit DeleteFileRequested(std::string path) : s_path(std::move(path)) {
        }

        std::string s_path;
};

struct DeleteNodeCommand {
        std::int64_t id;
};

struct RenameNodeCommand {
        std::int64_t id;
        std::string name;
};

struct CreateNodeCommand {
        std::int64_t parentId;
        SceneNodeType nodeType;
};

struct DeleteFileCommand {
        std::string path;
};

using PendingCommand = std::variant<DeleteNodeCommand, RenameNodeCommand, CreateNodeCommand, DeleteFileCommand>;