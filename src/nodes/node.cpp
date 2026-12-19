#include "node.hpp"

#include <algorithm>
#include <atomic>
#include <utility>

#include "../core/scene/scene.hpp"
#include "../core/util/util.hpp"

namespace {
        std::atomic<std::int64_t> nextNodeInstanceId{1};
}

Node::Node()
        : m_instanceId(nextNodeInstanceId.fetch_add(1, std::memory_order_relaxed)) {
        this->setName("Node");
}

Node::~Node() = default;

void Node::removeChild(const Node *child) {
        detachChild(child);
}

std::unique_ptr<Node> Node::detachChild(const Node *child) {
        const auto it = std::find_if(
                m_children.begin(),
                m_children.end(),
                [child](const std::unique_ptr<Node> &node) {
                        return node.get() == child;
                }
        );

        if (it == m_children.end())
                return nullptr;

        std::unique_ptr<Node> detached = std::move(*it);
        detached->m_parent = nullptr;
        m_children.erase(it);
        return detached;
}

LuaScript *Node::script() const {
        return m_script_.get();
}

Scene *Node::getScene() const {
        return m_scene;
}

Node *Node::getParent() const {
        return this->m_parent;
}

const std::vector<std::unique_ptr<Node> > &Node::getChildren() const {
        return m_children;
}

const std::string &Node::getName() const {
        return this->m_name;
}

std::int64_t Node::getInstanceId() const {
        return this->m_instanceId;
}

void Node::setName(const std::string &newName) {
        this->m_name = newName;
}

void Node::setScene(Scene *newScene) {
        this->m_scene = newScene;

        if (m_scene && m_scriptPending_) {
                const LoadScriptResult result = activatePendingScript();
                if (result.result != LoadResult::Success)
                        Util::Log::scriptLoadLog(result);
        }

        this->onTreeEnter(newScene);

        for (const auto &child: this->m_children) {
                child->setScene(newScene);
        }
}

void Node::addChild(std::unique_ptr<Node> child) {
        if (!child) {
                return;
        }

        child->m_parent = this;

        if (m_scene) {
                child->setScene(m_scene);
        }

        m_children.push_back(std::move(child));
}

LoadScriptResult Node::setScript(const char *path, const std::vector<std::string> &flags) {
        m_scriptPath_ = path;
        m_scriptFlags_ = flags;
        m_scriptPending_ = true;

        if (!m_scene) {
                return {
                        .result = LoadResult::Pending,
                        .message = "Script will load when Node enters a Scene"
                };
        }

        const LoadScriptResult result = activatePendingScript();
        if (result.result != LoadResult::Success)
                Util::Log::error(result.message);
        return result;
}

LoadScriptResult Node::activatePendingScript() {
        m_script_ = std::make_unique<LuaScript>(m_scene->lua(), *this);

        const LoadScriptResult result = m_script_->setScript(m_scriptPath_.c_str(), m_scriptFlags_);

        if (result.result == LoadResult::Success) {
                m_scene->lua().addScript(m_script_.get());
        } else {
                m_script_.reset();
        }

        m_scriptPending_ = false;
        return result;
}

Node *Node::getChild(const std::string &childName) const {
        for (const auto &child: m_children) {
                if (child->getName() == childName) {
                        return child.get();
                }
        }

        return nullptr;
}
