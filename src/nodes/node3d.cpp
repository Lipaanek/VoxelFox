#include "node3d.hpp"

Node3D::Node3D() {
        this->setName("Node3D");
}

Node3D::Node3D(const std::string &name) {
        this->m_name = name;
}

Node3D *Node3D::getParent() const {
        return dynamic_cast<Node3D *>(m_parent);
}

Transform3D Node3D::getTransform() const {
        return this->m_transform;
}

glm::mat4 Node3D::getGlobalMatrix() const {
        if (const Node3D *parent3D = getParent())
                return parent3D->getGlobalMatrix() * getLocalMatrix();

        return getLocalMatrix();
}

glm::mat4 Node3D::getLocalMatrix() const {
        return this->m_transform.getMatrix();
}

void Node3D::setPosition(const glm::vec3 &position) {
        this->m_transform.s_position = position;
}

void Node3D::setScale(const glm::vec3 &scale) {
        this->m_transform.s_scale = scale;
}

void Node3D::setRotation(const glm::quat &rotation) {
        this->m_transform.s_rotation = rotation;
}

glm::vec3 Node3D::getPosition() const {
        return this->m_transform.s_position;
}

glm::quat Node3D::getRotation() const {
        return this->m_transform.s_rotation;
}

glm::vec3 Node3D::getScale() const {
        return this->m_transform.s_scale;
}
