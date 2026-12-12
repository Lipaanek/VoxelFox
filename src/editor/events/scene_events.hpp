#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <variant>

#include "../../core/util/event_bus.hpp"

struct DeleteNodeRequested final : Util::Event {
    explicit DeleteNodeRequested(const std::int64_t id) : nodeId(id) {}
    std::int64_t nodeId;
};

struct RenameNodeRequested final : Util::Event {
    RenameNodeRequested(const std::int64_t id, std::string newName)
        : nodeId(id), name(std::move(newName)) {}

    std::int64_t nodeId;
    std::string name;
};

struct DeleteNodeCommand {
    std::int64_t id;
};

struct RenameNodeCommand {
    std::int64_t id;
    std::string name;
};

using PendingCommand = std::variant<DeleteNodeCommand, RenameNodeCommand>;