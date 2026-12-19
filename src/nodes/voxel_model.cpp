#include "voxel_model.hpp"

#include "core/resources/resource_types/mesh_resource.hpp"
#include "core/util/util.hpp"

#include <array>
#include <cmath>

#include "core/model_loading/voxelizer.hpp"
#include "core/scene/scene.hpp"

namespace {
        constexpr int kVerticesPerFace = 4;
        constexpr int kFaces = 6;
        constexpr int kVertexCount = kFaces * kVerticesPerFace;

        constexpr glm::vec3 kCubeNormals[kFaces] = {
                {0.0f, 0.0f, -1.0f},
                {0.0f, 0.0f, 1.0f},
                {-1.0f, 0.0f, 0.0f},
                {1.0f, 0.0f, 0.0f},
                {0.0f, -1.0f, 0.0f},
                {0.0f, 1.0f, 0.0f}
        };

        constexpr glm::vec3 kCubeCorners[kFaces][kVerticesPerFace] = {
                {{-0.5f, -0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f}, {0.5f, 0.5f, -0.5f}, {0.5f, -0.5f, -0.5f}},
                {{-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f}, {0.5f, 0.5f, 0.5f}, {-0.5f, 0.5f, 0.5f}},
                {{-0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, 0.5f}, {-0.5f, 0.5f, 0.5f}, {-0.5f, 0.5f, -0.5f}},
                {{0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, -0.5f}, {0.5f, 0.5f, 0.5f}},
                {{-0.5f, -0.5f, 0.5f}, {-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, 0.5f}},
                {{-0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, -0.5f}}
        };

        constexpr glm::vec2 kUvData[kVerticesPerFace] = {
                {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}
        };
}

VoxelModel::VoxelModel() {
        this->setName("VoxelModel");
}

VoxelModel::VoxelModel(const std::string &name, const float gridSize)
        : MeshInstance3D(name), m_gridSize(gridSize) {
}

VoxelModel::~VoxelModel() = default;

float VoxelModel::getGridSize() const {
        return m_gridSize;
}

glm::ivec3 VoxelModel::worldToGrid(const glm::vec3 position) const {
        return {glm::floor(position / m_gridSize)};
}

glm::vec3 VoxelModel::gridToWorld(const glm::ivec3 position) const {
        return glm::vec3(position) * m_gridSize;
}

glm::ivec3 VoxelModel::snapToGrid(const glm::vec3 worldPos) const {
        return worldToGrid(worldPos);
}

VoxelHash VoxelModel::computeHash(const glm::ivec3 pos) const {
        const uint32_t ux = static_cast<uint32_t>(pos.x) ^ 0x80000000u;
        const uint32_t uy = static_cast<uint32_t>(pos.y) ^ 0x80000000u;
        const uint32_t uz = static_cast<uint32_t>(pos.z) ^ 0x80000000u;

        uint64_t h = 1469598103934665603ULL;
        h ^= ux;
        h *= 1099511628211ULL;
        h ^= uy;
        h *= 1099511628211ULL;
        h ^= uz;
        h *= 1099511628211ULL;
        return h;
}

void VoxelModel::voxelize(const MeshData &mesh) {
        Voxelizer voxelizer;
        const std::vector<GPUVoxel> gpuVoxels = voxelizer.voxelize(mesh, this->m_gridSize);

        glm::vec3 minCorner = mesh.s_vertices[0].s_position;
        for (const auto &vertex: mesh.s_vertices) {
                minCorner = glm::min(minCorner, vertex.s_position);
        }

        for (const auto &voxel: gpuVoxels) {
                const glm::ivec3 gridPos = worldToGrid(voxel.position);

                const VoxelHash hash = computeHash(gridPos);

                if (m_voxelSet.contains(hash))
                        continue;

                m_voxelSet.insert(hash);
                m_voxelPositions.push_back(gridPos);
                m_voxelColors.push_back(voxel.color);
        }

        this->m_status = ModelStatus::Unbaked;

        if (this->getScene() == nullptr) return;

        this->bake();
}

void VoxelModel::addVoxel(const glm::vec3 worldPos, const glm::vec3 color) {
        const glm::ivec3 gridPos = snapToGrid(worldPos);
        const VoxelHash hash = computeHash(gridPos);

        if (m_voxelSet.contains(hash)) return;

        m_voxelSet.insert(hash);
        m_voxelPositions.emplace_back(gridPos);
        m_voxelColors.emplace_back(color);

        this->m_status = ModelStatus::Unbaked;
}

MeshData VoxelModel::buildMeshData() const {
        MeshData data;

        data.s_vertices.reserve(kVertexCount * static_cast<size_t>(m_voxelPositions.size()));
        data.s_indices.reserve(6 * static_cast<size_t>(m_voxelPositions.size()));

        std::array < bool, kFaces > visibleFaces{};

        size_t vertexOffset = 0;

        for (size_t i = 0; i < m_voxelPositions.size(); ++i) {
                glm::ivec3 pos = m_voxelPositions[i];
                glm::vec3 worldCenter = glm::vec3(pos) * m_gridSize;
                glm::vec3 color = m_voxelColors[i];

                const auto checkNeighbor = [&](const int dx, const int dy, const int dz) -> bool {
                        return m_voxelSet.contains(computeHash(glm::ivec3(pos.x + dx, pos.y + dy, pos.z + dz)));
                };

                visibleFaces[0] = !checkNeighbor(0, 0, -1);
                visibleFaces[1] = !checkNeighbor(0, 0, 1);
                visibleFaces[2] = !checkNeighbor(-1, 0, 0);
                visibleFaces[3] = !checkNeighbor(1, 0, 0);
                visibleFaces[4] = !checkNeighbor(0, -1, 0);
                visibleFaces[5] = !checkNeighbor(0, 1, 0);

                for (int face = 0; face < kFaces; ++face) {
                        if (!visibleFaces[face]) continue;

                        for (int v = 0; v < kVerticesPerFace; ++v) {
                                glm::vec3 worldPos = worldCenter + kCubeCorners[face][v] * m_gridSize;
                                data.s_vertices.emplace_back(
                                        worldPos,
                                        kCubeNormals[face],
                                        kUvData[v],
                                        color
                                );
                        }

                        data.s_indices.push_back(static_cast<GLuint>(vertexOffset + 0));
                        data.s_indices.push_back(static_cast<GLuint>(vertexOffset + 1));
                        data.s_indices.push_back(static_cast<GLuint>(vertexOffset + 2));
                        data.s_indices.push_back(static_cast<GLuint>(vertexOffset + 2));
                        data.s_indices.push_back(static_cast<GLuint>(vertexOffset + 3));
                        data.s_indices.push_back(static_cast<GLuint>(vertexOffset + 0));

                        vertexOffset += kVerticesPerFace;
                }
        }

        return data;
}

void VoxelModel::bake() {
        if (m_voxelPositions.empty()) {
                this->m_status = ModelStatus::Baked;
                return;
        }

        const MeshData meshData = buildMeshData();

        if (auto *scene = getScene()) {
                const ResourceID meshID = getMesh();
                if (meshID != 0) {
                        if (const auto resource = scene->getResourceManager().getResource<MeshResource>(meshID)) {
                                if (!resource->setup(meshData))
                                        return;
                        } else {
                                Util::Log::error("VoxelModel: existing mesh resource was not found");
                                return;
                        }
                } else {
                        const auto resource = scene->getResourceManager().create<MeshResource>(
                                [&meshData](MeshResource &meshResource) {
                                        return meshResource.setup(meshData);
                                }
                        );
                        if (!resource)
                                return;
                        setMesh(resource->getID());
                }
        }

        this->m_status = ModelStatus::Baked;
}

void VoxelModel::onTreeEnter(Scene *newScene) {
        (void) newScene;
        this->bake();
}
