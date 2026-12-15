#pragma once

#include "node3d.hpp"
#include <glm/glm.hpp>

#include "core/resources/resource.hpp"

class MeshInstance3D : public Node3D {
private:
        ResourceID m_meshID = 0;
        glm::vec3 m_color{1.0f};

public:
        MeshInstance3D();

        explicit MeshInstance3D(const std::string &name);

        void setMesh(ResourceID meshID);

        [[nodiscard]] ResourceID getMesh() const;

        void setColor(glm::vec3 color);

        [[nodiscard]] glm::vec3 getColor() const;

        NODE_PROPERTIES(
                                MeshInstance3D,
                                Node3D,
                                NODE_RESOURCE_PROPERTY(MeshInstance3D, "mesh", "Mesh", &MeshInstance3D::getMesh,
 &MeshInstance3D::setMesh, NodePropertyResourceType::Mesh),
                        NODE_PROPERTY(MeshInstance3D, "color", "Color", &MeshInstance3D::getColor,
 &MeshInstance3D::setColor, NodePropertyFlags::None)
        )
};
