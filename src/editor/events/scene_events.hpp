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
        RenameNodeRequested(const std::int64_t id, std::string newName)
                : nodeId(id), name(std::move(newName)) {
        }

        std::int64_t nodeId;
        std::string name;
};

struct CreateNodeRequested final : Util::Event {
        CreateNodeRequested(const std::int64_t parentNodeId, const SceneNodeType type)
                : parentId(parentNodeId), nodeType(type) {
        }

        std::int64_t parentId;
        SceneNodeType nodeType;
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

using PendingCommand = std::variant<DeleteNodeCommand, RenameNodeCommand, CreateNodeCommand>;