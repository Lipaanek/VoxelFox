#pragma once

#include <string>
#include <vector>
#include <memory>
#include <cstdint>

#include "../core/scripting/lua_script.hpp"
#include "../core/scripting/nodes/lua_node_bindings.hpp"
#include "node_properties.hpp"
#include "core/util/util.hpp"

class Scene;

class Node {
private:
        std::string m_scriptPath_;
        std::vector<std::string> m_scriptFlags_;
        bool m_scriptPending_ = false;

        bool m_visible = true;

        LoadScriptResult activatePendingScript();

public:
        Node();

        virtual ~Node();

        virtual void onTreeEnter(Scene *newScene) {
                if (this->m_script_ == nullptr) return;
                this->m_script_->call("on_tree_enter", [newScene](lua_State *L) {
                        LuaNodeBindings::pushSceneObject(L, *newScene);
                });
        }

        virtual void onTreeExit(Scene *currentScene) {
                if (this->m_script_ == nullptr) return;
                this->m_script_->call("on_tree_exit", [currentScene](lua_State *L) {
                        LuaNodeBindings::pushSceneObject(L, *currentScene);
                });
        }

        void setVisible(const bool value) {
                this->m_visible = value;
        }

        void addChild(std::unique_ptr<Node> child);

        void removeChild(const Node *child);

        std::unique_ptr<Node> detachChild(const Node *child);

        [[nodiscard]] bool hasChildren() const {
                return !this->m_children.empty();
        }

        [[nodiscard]] bool isVisible() const {
                return m_visible;
        }

        LoadScriptResult setScript(const char *path, const std::vector<std::string> &flags);

        [[nodiscard]] Node *getChild(const std::string &childName) const;

        [[nodiscard]] LuaScript *script() const;

        [[nodiscard]] Scene *getScene() const;

        [[nodiscard]] virtual Node *getParent() const;

        [[nodiscard]] const std::vector<std::unique_ptr<Node> > &getChildren() const;

        [[nodiscard]] const std::string &getName() const;

        [[nodiscard]] std::int64_t getInstanceId() const;

        void setName(const std::string &newName);

        void setScene(Scene *newScene);

        NODE_PROPERTIES_ROOT(Node,
                             NODE_PROPERTY (Node, "name", "Name", &Node::getName, &Node::setName, NodePropertyFlags::None),
                             NODE_PROPERTY(Node, "visible", "Visible", &Node::isVisible, &Node::setVisible, NodePropertyFlags::None)
        )

protected:
        Scene *m_scene = nullptr;
        Node *m_parent = nullptr;

        std::vector<std::unique_ptr<Node> > m_children;
        std::string m_name;
        std::int64_t m_instanceId;

        std::unique_ptr<LuaScript> m_script_;
};
