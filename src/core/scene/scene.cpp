#include "scene.hpp"

#include <iostream>
#include <utility>

#include "../events/node_events.hpp"
#include "../../nodes/node3d.hpp"

namespace {
        Node *findNodeRecursive(Node *node, const std::int64_t instanceId) {
                if (!node)
                        return nullptr;
                if (node->getInstanceId() == instanceId)
                        return node;

                for (const auto &child: node->getChildren()) {
                        if (Node *found = findNodeRecursive(child.get(), instanceId))
                                return found;
                }
                return nullptr;
        }
}

Scene::Scene() = default;

Scene::~Scene() {
        m_root.reset();
        m_eventBus_.unsubscribeOwner(this);
}

Node *Scene::findNode(const std::int64_t instanceId) const {
        return findNodeRecursive(m_root.get(), instanceId);
}

void Scene::addUIElement(UIElement element) {
        m_uiElements.push_back(std::move(element));
}

std::vector<UIElement> &Scene::getUIElements() {
        return m_uiElements;
}

const std::vector<UIElement> &Scene::getUIElements() const {
        return m_uiElements;
}

void Scene::printTree() {
        if (!m_root) {
                Util::Log::log("Scene is empty");
                return;
        }

        auto printNode = [&](auto &&self, const Node *node,
                             const std::string &prefix, const bool isLast) -> void {
                std::cout << prefix
                                << (isLast ? "└── " : "├── ")
                                << node->getName() << '\n';

                const auto &children = node->getChildren();

                for (size_t i = 0; i < children.size(); ++i) {
                        self(
                                self,
                                children[i].get(),
                                prefix + (isLast ? "    " : "│   "),
                                i == children.size() - 1
                        );
                }
        };

        std::cout << m_root->getName() << '\n';

        const auto &children = m_root->getChildren();

        for (size_t i = 0; i < children.size(); ++i) {
                printNode(
                        printNode,
                        children[i].get(),
                        "",
                        i == children.size() - 1
                );
        }
}
