#pragma once

#include <cstdint>
#include <string>

#include "../../core/util/event_bus.hpp"

struct DeleteNodeRequested final : Util::Event {
    explicit DeleteNodeRequested(const std::int64_t id) : nodeId(id) {}
    std::int64_t nodeId;
};

struct DeleteNodeCommand {
    std::int64_t id;
};

struct RenameNodeCommand {
    std::int64_t id;
    std::string name;
};

using PendingCommand = std::variant<DeleteNodeCommand, RenameNodeCommand>;