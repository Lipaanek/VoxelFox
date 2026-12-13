#pragma once

#include "node.hpp"
#include "transform3d.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

class Node3D : public Node {
public:
        Node3D();

        ~Node3D() override = default;

        explicit Node3D(const std::string &name);

        void setPosition(const glm::vec3 &position);

        void setScale(const glm::vec3 &scale);

        void setRotation(const glm::quat &rotation);

        [[nodiscard]] glm::mat4 getLocalMatrix() const;

        [[nodiscard]] glm::mat4 getGlobalMatrix() const;

        [[nodiscard]] glm::vec3 getPosition() const;

        [[nodiscard]] glm::vec3 getScale() const;

        [[nodiscard]] glm::quat getRotation() const;

        [[nodiscard]] Node3D *getParent() const override;

        [[nodiscard]] Transform3D getTransform() const;

        NODE_PROPERTIES(
                                Node3D,
                                Node,
                                NODE_PROPERTY (Node3D, "position", "Position", &Node3D::getPosition,
 &Node3D::setPosition, NodePropertyFlags::None),
                        NODE_PROPERTY(Node3D, "rotation", "Rotation", &Node3D::getRotation, &Node3D::setRotation,
                                      NodePropertyFlags::None),
                        NODE_PROPERTY(Node3D, "scale", "Scale", &Node3D::getScale, &Node3D::setScale,
                                      NodePropertyFlags::None)
        )

protected:
        Transform3D m_transform{};
};