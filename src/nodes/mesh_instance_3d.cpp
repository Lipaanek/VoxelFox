#include "mesh_instance_3d.hpp"

MeshInstance3D::MeshInstance3D() {
        this->setName("MeshInstance3D");
}

void MeshInstance3D::setMesh(const ResourceID meshID) {
        this->m_meshID = meshID;
}

ResourceID MeshInstance3D::getMesh() const {
        return this->m_meshID;
}

void MeshInstance3D::setColor(const glm::vec3 color) {
        this->m_color = color;
}

glm::vec3 MeshInstance3D::getColor() const {
        return this->m_color;
}

MeshInstance3D::MeshInstance3D(const std::string &name) {
        this->setName(name);
}
