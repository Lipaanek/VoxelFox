#pragma once

#include <string>
#include <vector>
#include <memory>
#include <cstdint>

#include "../core/scripting/lua_script.hpp"
#include "core/util/util.hpp"

class Scene;

class Node {
private:
    std::string m_scriptPath_;
    std::vector<std::string> m_scriptFlags_;
    bool m_scriptPending_ = false;

    LoadScriptResult activatePendingScript();

public:
    Node();
    virtual ~Node();

    virtual void onTreeEnter(Scene* newScene) {
        if (this->m_script_ == nullptr) return;

        if (!this->m_script_->call("enter_tree")) {
            Util::Log::warning("Function 'enter_tree' doesn't exist");
        }
    }

    virtual void onTreeExit(Scene* currentScene) {
        if (this->m_script_ == nullptr) return;

        if (!this->m_script_->call("exit_tree")) {
            Util::Log::warning("Function 'exit_tree' doesn't exist");
        }
    }

    void addChild(std::unique_ptr<Node> child);
    void removeChild(const Node* child);

    bool hasChildren() {
        return !this->m_children.empty();
    }

    LoadScriptResult setScript(const char* path, const std::vector<std::string>& flags);

    [[nodiscard]] Node* getChild(const std::string& childName) const;
    [[nodiscard]] LuaScript* script() const;
    [[nodiscard]] Scene* getScene() const;
    [[nodiscard]] virtual Node* getParent() const;
    [[nodiscard]] const std::vector<std::unique_ptr<Node>>& getChildren() const;
    [[nodiscard]] const std::string& getName() const;
    [[nodiscard]] std::int64_t getInstanceId() const;

    void setName(const std::string& newName);
    void setScene(Scene* newScene);

protected:
    Scene* m_scene = nullptr;
    Node* m_parent = nullptr;

    std::vector<std::unique_ptr<Node>> m_children;
    std::string m_name;
    std::int64_t m_instanceId;

    std::unique_ptr<LuaScript> m_script_;
};
