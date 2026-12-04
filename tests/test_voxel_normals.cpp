#include "catch_amalgamated.hpp"

#include "nodes/voxel.hpp"
#include "nodes/voxel_model.hpp"

namespace {

void requireOutwardTriangleNormals(const MeshData& mesh) {
    REQUIRE(mesh.s_indices.size() % 3 == 0);
    for (size_t index = 0; index < mesh.s_indices.size(); index += 3) {
        const Vertex& a = mesh.s_vertices[mesh.s_indices[index]];
        const Vertex& b = mesh.s_vertices[mesh.s_indices[index + 1]];
        const Vertex& c = mesh.s_vertices[mesh.s_indices[index + 2]];
        const glm::vec3 geometricNormal = glm::cross(b.s_position - a.s_position, c.s_position - a.s_position);
        REQUIRE(glm::dot(geometricNormal, a.s_normal) > 0.0f);
    }
}

}

TEST_CASE("Voxel faces wind consistently with outward normals") {
    Voxel voxel;
    requireOutwardTriangleNormals(voxel.buildMeshData());
}

TEST_CASE("Voxel model faces wind consistently with outward normals and preserve color") {
    VoxelModel model("test", 1.0f);
    const glm::vec3 color { 0.4f, 0.2f, 0.8f };
    model.addVoxel({ 0.5f, 0.5f, 0.5f }, color);

    const MeshData mesh = model.buildMeshData();
    REQUIRE(mesh.s_vertices.size() == 24);
    requireOutwardTriangleNormals(mesh);

    for (const Vertex& vertex : mesh.s_vertices)
        REQUIRE(vertex.s_color == color);
}
