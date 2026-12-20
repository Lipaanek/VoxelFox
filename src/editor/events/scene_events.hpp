#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <variant>

#include "../../core/util/event_bus.hpp"
#include "../node_type.hpp"

struct DeleteNodeRequested final : Util::Event {
        explicit DeleteNodeRequested(const std::int64_t id) : s_nodeId(id) {
        }

        std::int64_t s_nodeId;
};

struct RenameNodeRequested final : Util::Event {
        explicit RenameNodeRequested(const std::int64_t id, std::string newName)
                : s_nodeId(id), s_name(std::move(newName)) {
        }

        std::int64_t s_nodeId;
        std::string s_name;
};

struct RenameFileRequested final : Util::Event {
        explicit RenameFileRequested(std::string filePath, std::string newName)
                : s_filePath(std::move(filePath)), s_name(std::move(newName)) {
        }

        std::string s_filePath;
        std::string s_name;
};

struct CreateNodeRequested final : Util::Event {
        explicit CreateNodeRequested(const std::int64_t parentNodeId, const SceneNodeType type)
                : s_parentId(parentNodeId), s_nodeType(type) {
        }

        std::int64_t s_parentId;
        SceneNodeType s_nodeType;
};

struct DeleteFileRequested : Util::Event {
        explicit DeleteFileRequested(std::string path) : s_path(std::move(path)) {
        }

        std::string s_path;
};

struct DeleteNodeCommand {
        std::int64_t s_id;
};

struct RenameNodeCommand {
        std::int64_t s_id;
        std::string s_name;
};

struct CreateNodeCommand {
        std::int64_t s_parentId;
        SceneNodeType s_nodeType;
};

struct DeleteFileCommand {
        std::string s_path;
};

struct RenameFileCommand {
        std::string s_path;
        std::string s_newName;
};

using PendingCommand = std::variant<DeleteNodeCommand, RenameNodeCommand, CreateNodeCommand, DeleteFileCommand, RenameFileCommand>;