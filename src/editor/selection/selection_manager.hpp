#pragma once

#include <optional>

#include "../../nodes/node.hpp"
#include "../../core/scene/scene.hpp"

class SelectionManager {
public:
        void select(std::int64_t nodeId) { m_selectedNodeId = nodeId; }
        void select(std::string path) { m_selectedFilePath = path; }

        void clear() { m_selectedNodeId.reset(); m_selectedFilePath.reset(); }

        [[nodiscard]] Node *selectedNode(const Scene &scene) const {
                if (m_selectedNodeId) {
                        return scene.findNode(m_selectedNodeId.value());
                }

                return nullptr;
        }

        [[nodiscard]] std::optional<std::string> selectedFilePath() const {
                return m_selectedFilePath;
        }

private:
        std::optional<std::int64_t> m_selectedNodeId;
        std::optional<std::string> m_selectedFilePath;
};
