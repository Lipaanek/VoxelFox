#pragma once

#include <memory>
#include <string>
#include <variant>
#include <vector>
#include "../../nodes/node.hpp"
#include "../lighting/lighting.hpp"
#include "core/gui/ui_element.hpp"
#include "core/resources/resource_manager.hpp"
#include "core/util/util.hpp"
#include "core/util/event_bus.hpp"

struct NodeDeleteRequest {
    std::int64_t id;
};

struct NodeRenameRequest {
    std::int64_t id;
    std::string name;
};

using NodeRequest = std::variant<
    NodeDeleteRequest,
    NodeRenameRequest
>;

class Scene {
private:
    Util::EventBus m_eventBus_;
    LuaEngine m_lua_;
    std::unique_ptr<Node> m_root = nullptr;
    Lighting m_lighting;
    std::vector<UIElement> m_uiElements;
    ResourceManager m_resourceManager;

    std::vector<NodeRequest> m_nodeRequests;

public:
    Scene();
    virtual ~Scene();

    void setRoot(std::unique_ptr<Node> newRoot) {
        this->m_root = std::move(newRoot);

        if (this->m_root) {
            this->m_root->setScene(this);
        }
    }

    void requestNodeAction(NodeRequest request) {
        m_nodeRequests.push_back(std::move(request));
    }

    void processNodeRequests();

    Node* getRoot() const { return this->m_root.get(); }
    LuaEngine& lua() { return m_lua_; }
    Util::EventBus& eventBus() { return m_eventBus_; }

    void addUIElement(UIElement element);

    [[nodiscard]] Node* findNode(std::int64_t instanceId) const;
    [[nodiscard]] std::vector<UIElement>& getUIElements();
    [[nodiscard]] const std::vector<UIElement>& getUIElements() const;

    virtual void update(const float dt) {
        this->m_lua_.runUpdate(dt);
    }

    void ready() const {
        Util::Log::log("Scene ready");

        this->m_lua_.runReady();
    }

    Lighting& getLighting() {
        return this->m_lighting;
    }

    ResourceManager& getResourceManager() {
        return this->m_resourceManager;
    }

    const ResourceManager& getResourceManager() const {
        return this->m_resourceManager;
    }

    const Lighting& getLighting() const {
        return this->m_lighting;
    }
};
