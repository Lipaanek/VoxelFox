#include "voxel.hpp"

#include <iterator>

#include "core/scene/scene.hpp"
#include "core/resources/resource_types/mesh_resource.hpp"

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

        constexpr GLuint kIndicesData[] = {
                0, 1, 2, 2, 3, 0,
                4, 5, 6, 6, 7, 4,
                8, 9, 10, 10, 11, 8,
                12, 13, 14, 14, 15, 12,
                16, 17, 18, 18, 19, 16,
                20, 21, 22, 22, 23, 20,
        };

        constexpr glm::vec2 kUvData[kVerticesPerFace] = {
                {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}
        };
}

Voxel::Voxel() {
        this->m_name = "Voxel";
}

Voxel::Voxel(const std::string &name) : MeshInstance3D(name) {
}

void Voxel::onTreeEnter(Scene *newScene) {
        if (this->getMesh() != 0)
                return;

        const MeshData data = buildMeshData();
        if (const auto resource = newScene->getResourceManager().create<MeshResource>(
                [&data](MeshResource &meshResource) {
                        return meshResource.setup(data);
                }))
                setMesh(resource->getID());
}

Voxel::~Voxel() = default;

MeshData Voxel::buildMeshData() const {
        MeshData data;

        data.s_vertices.reserve(kVertexCount);
        data.s_indices.assign(std::begin(kIndicesData), std::end(kIndicesData));

        for (int face = 0; face < kFaces; ++face) {
                for (int i = 0; i < kVerticesPerFace; ++i) {
                        data.s_vertices.emplace_back(
                                m_size * kCubeCorners[face][i],
                                kCubeNormals[face],
                                kUvData[i],
                                glm::vec3(1.0f)
                        );
                }
        }

        return data;
}

float Voxel::getSize() const {
        return m_size;
}

void Voxel::setSize(const float size) {
        this->m_size = size;
        if (auto *scene = this->getScene()) {
                const MeshData data = buildMeshData();
                const ResourceID id = getMesh();

                if (id != 0) {
                        if (const auto resource = scene->getResourceManager().getResource<MeshResource>(id)) {
                                resource->setup(data);
                                return;
                        }
                }

                if (auto resource = scene->getResourceManager().create<MeshResource>(
                        [&data](MeshResource &meshResource) {
                                return meshResource.setup(data);
                        }))
                        setMesh(resource->getID());
        }
}