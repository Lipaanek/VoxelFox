#pragma once

#include "mesh_instance_3d.hpp"
#include "core/renderer/mesh/mesh_data.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <unordered_set>
#include <cstdint>

using VoxelHash = uint64_t;

enum class ModelStatus {
        Baked,
        Unbaked
};

class VoxelModel : public MeshInstance3D {
private:
        float m_gridSize = 1.0f;

        std::vector<glm::ivec3> m_voxelPositions;
        std::vector<glm::vec3> m_voxelColors;
        std::unordered_set<VoxelHash> m_voxelSet;

        glm::ivec3 snapToGrid(glm::vec3 worldPos) const;

        VoxelHash computeHash(glm::ivec3 pos) const;

        glm::ivec3 worldToGrid(glm::vec3 position) const;

        glm::vec3 gridToWorld(glm::ivec3 position) const;

        ModelStatus m_status = ModelStatus::Unbaked;

public:
        VoxelModel();

        explicit VoxelModel(const std::string &name, float gridSize);

        ~VoxelModel() override;

        [[nodiscard]] float getGridSize() const;

        void addVoxel(glm::vec3 worldPos, glm::vec3 color = {1.0f, 1.0f, 1.0f});

        void bake();

        void voxelize(const MeshData &mesh);

        [[nodiscard]] MeshData buildMeshData() const;

        void onTreeEnter(Scene *newScene) override;

        NODE_PROPERTIES(
                VoxelModel,
                MeshInstance3D,
                NODE_PROPERTY (VoxelModel, "grid_size", "Grid Size", &VoxelModel::getGridSize, nullptr,
                NodePropertyFlags::ReadOnly)

        )
};
