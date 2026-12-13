#pragma once

#include "mesh_instance_3d.hpp"
#include <glm/glm.hpp>
#include "../core/renderer/mesh/mesh_data.hpp"

class Voxel : public MeshInstance3D {
private:
        float m_size = 1.0f;
        glm::vec3 m_color{1.0f};
        using MeshInstance3D::setMesh;

public:
        Voxel();

        explicit Voxel(const std::string &name);

        ~Voxel() override;

        void onTreeEnter(Scene *newScene) override;

        [[nodiscard]] MeshData buildMeshData() const;

        [[nodiscard]] float getSize() const;

        void setSize(float size);

        NODE_PROPERTIES(
                                Voxel,
                                MeshInstance3D,
                                NODE_PROPERTY (Voxel, "mesh", "Mesh", &MeshInstance3D::getMesh, nullptr,
                                NodePropertyFlags::ReadOnly),
                        NODE_PROPERTY(Voxel, "size", "Size", &Voxel::getSize, &Voxel::setSize, NodePropertyFlags::None)
        )
};