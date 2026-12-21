#pragma once
#include "../resource.hpp"
#include "../../../../thirdparty/glad/glad.h"
#include "../../renderer/buffer.hpp"
#include "../../renderer/layout.hpp"
#include "../../renderer/vertex_array.hpp"
#include "../../renderer/mesh/mesh_data.hpp"
#include "../../renderer/mesh/vertex.hpp"

struct MeshResourceLoadInfo : ResourceLoadInfo {
        std::string s_resourcePath;
};

struct MeshAssetRefs : AssetRefs {
        std::string objectFile;
        std::string materialFile;
};

class MeshResource : public Resource {
private:
        MeshAssetRefs m_assetRefs;

        VertexArray m_vao;
        Buffer m_vbo{BufferType::ArrayBuffer};
        Buffer m_ebo{BufferType::ElementBuffer};

        Layout m_layout3D = {
                {
                        {.location = 0, .size = 3, .type = GL_FLOAT, .offset = offsetof(Vertex, s_position)}, // Vertex positions
                        {.location = 1, .size = 3, .type = GL_FLOAT, .offset = offsetof(Vertex, s_normal)}, // Vertex normals
                        {.location = 2, .size = 2, .type = GL_FLOAT, .offset = offsetof(Vertex, s_texCoord)}, // Vertex UVs
                        {.location = 3, .size = 3, .type = GL_FLOAT, .offset = offsetof(Vertex, s_color)}, // Vertex colors
                },
                sizeof(Vertex)
        };

        GLsizei m_indexCount = 0;

public:
        MeshResource() = default;

        bool setup(const MeshData &data);

        bool loadFromFiles(const MeshAssetRefs &assetRefs);

        bool loadFromFile(const ResourceLoadInfo &loadInfo) override;

        Buffer &getVBO() { return m_vbo; }
        Buffer &getEBO() { return m_ebo; }
        VertexArray &getVAO() { return m_vao; }
        [[nodiscard]] GLsizei getIndexCount() const { return m_indexCount; }

        [[nodiscard]] const MeshAssetRefs &getRefs() const override { return m_assetRefs; }
};
