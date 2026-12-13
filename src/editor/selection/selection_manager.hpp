#pragma once

#include <optional>

#include "../../nodes/node.hpp"
#include "../../core/scene/scene.hpp"

class SelectionManager {
public:
        void select(std::int64_t nodeId) { m_selectedNodeId = nodeId; }
        void clear() { m_selectedNodeId.reset(); }

        [[nodiscard]] Node *selectedNode(const Scene &scene) const {
                if (m_selectedNodeId) {
                        return scene.findNode(m_selectedNodeId.value());
                }

                return nullptr;
        }

private:
        std::optional<std::int64_t> m_selectedNodeId;
};
