#include "voxelizer.hpp"

#include "../renderer/buffer.hpp"
#include "../renderer/shader.hpp"
#include "../renderer/shader_program.hpp"
#include "../util/util.hpp"

#include <glad/glad.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>
#include <vector>

namespace {
        constexpr char kComputeShaderPath[] = "assets/shaders/voxelizer.comp";
        constexpr unsigned int kWorkGroupSize = 256;
        constexpr size_t kMaxCellCount = 1u << 22;

        struct TriData {
                glm::vec4 p0;
                glm::vec4 p1;
                glm::vec4 p2;
                glm::vec4 color;
        };

        unsigned int ceilDiv(unsigned int numerator, unsigned int denominator) {
                return (numerator + denominator - 1) / denominator;
        }

        ShaderProgram &computeProgram() {
                static ShaderProgram *program = nullptr;
                if (program == nullptr) {
                        auto *comp = new Shader(kComputeShaderPath, ShaderType::Compute);
                        program = new ShaderProgram;
                        if (comp->compile() == 0) {
                                Util::Log::error("Voxelizer: failed to compile compute shader");
                                return *program;
                        }
                        program->attach(*comp);
                        program->link();
                }
                return *program;
        }
} // namespace

std::vector<GPUVoxel> Voxelizer::voxelize(const MeshData &mesh, float gridSize) {
        if (mesh.s_vertices.empty() || mesh.s_indices.size() < 3) {
                Util::Log::error("Voxelizer: mesh has no vertices or triangles");
                return {};
        }

        glm::vec3 minCorner = mesh.s_vertices[0].s_position;
        glm::vec3 maxCorner = mesh.s_vertices[0].s_position;
        for (const auto &vertex: mesh.s_vertices) {
                minCorner = glm::min(minCorner, vertex.s_position);
                maxCorner = glm::max(maxCorner, vertex.s_position);
        }

        const glm::vec3 extent = maxCorner - minCorner;
        const glm::uvec3 gridDims(
                std::max(1u, static_cast<unsigned int>(std::ceil(extent.x / gridSize))),
                std::max(1u, static_cast<unsigned int>(std::ceil(extent.y / gridSize))),
                std::max(1u, static_cast<unsigned int>(std::ceil(extent.z / gridSize))));

        const unsigned long long totalCells =
                        static_cast<unsigned long long>(gridDims.x) * gridDims.y * gridDims.z;
        const size_t cellCount = static_cast<size_t>(std::min<unsigned long long>(totalCells, kMaxCellCount));

        if (totalCells > kMaxCellCount)
                Util::Log::error("Voxelizer: grid too large (" + std::to_string(totalCells)
                                 + " cells), clamped to " + std::to_string(kMaxCellCount));

        std::vector<TriData> tris;
        tris.reserve(mesh.s_indices.size() / 3);
        for (size_t i = 0; i + 2 < mesh.s_indices.size(); i += 3) {
                const Vertex &a = mesh.s_vertices[mesh.s_indices[i]];
                const Vertex &b = mesh.s_vertices[mesh.s_indices[i + 1]];
                const Vertex &c = mesh.s_vertices[mesh.s_indices[i + 2]];
                tris.push_back({
                        glm::vec4(a.s_position, 1.0f),
                        glm::vec4(b.s_position, 1.0f),
                        glm::vec4(c.s_position, 1.0f),
                        glm::vec4((a.s_color + b.s_color + c.s_color) / 3.0f, 1.0f)
                });
        }

        const unsigned int triCount = static_cast<unsigned int>(tris.size());

        ShaderProgram &program = computeProgram();
        if (program.getID() == 0) {
                Util::Log::error("Voxelizer: compute program unavailable");
                return {};
        }

        const GLint originLoc = glGetUniformLocation(program.getID(), "gridOrigin");
        const GLint dimsLoc = glGetUniformLocation(program.getID(), "gridDims");
        const GLint sizeLoc = glGetUniformLocation(program.getID(), "gridSize");
        const GLint triCountLoc = glGetUniformLocation(program.getID(), "triCount");
        const GLint cellLimitLoc = glGetUniformLocation(program.getID(), "cellLimit");
        if (originLoc == -1 || dimsLoc == -1 || sizeLoc == -1 || triCountLoc == -1 || cellLimitLoc == -1) {
                Util::Log::error("Voxelizer: compute uniforms not found");
                return {};
        }

        Buffer voxelBuf(BufferType::InstanceBuffer);
        voxelBuf.upload(nullptr, cellCount * sizeof(GPUVoxel), GL_DYNAMIC_READ);

        Buffer triBuf(BufferType::InstanceBuffer);
        triBuf.upload(tris.data(), tris.size() * sizeof(TriData), GL_STATIC_DRAW);

        Buffer counterBuf(BufferType::InstanceBuffer);
        constexpr GLuint zeroCount = 0;
        counterBuf.upload(&zeroCount, sizeof(GLuint), GL_DYNAMIC_READ);

        Buffer occupiedBuf(BufferType::InstanceBuffer);
        std::vector<GLuint> unoccupied(cellCount, 0u);
        occupiedBuf.upload(unoccupied.data(), unoccupied.size() * sizeof(GLuint), GL_DYNAMIC_DRAW);

        program.setUniform("gridOrigin", minCorner);
        program.setUniform("gridDims", glm::vec3(gridDims));
        program.setUniform("gridSize", gridSize);
        program.setUniform("triCount", triCount);
        program.setUniform("cellLimit", static_cast<unsigned int>(cellCount));
        program.setStorageBuffer(0, voxelBuf);
        program.setStorageBuffer(1, triBuf);
        program.setStorageBuffer(2, counterBuf);
        program.setStorageBuffer(3, occupiedBuf);

        program.dispatch(ceilDiv(triCount, kWorkGroupSize), 1, 1);

        // glGetBufferSubData below already synchronizes with the GPU, so no glFinish().
        glMemoryBarrier(GL_ALL_BARRIER_BITS);

        std::vector<GLuint> counter(1);
        counterBuf.read(counter);
        const size_t voxelCount = std::min<size_t>(counter[0], cellCount);

        std::vector<GPUVoxel> voxels;
        voxels.resize(voxelCount);
        if (voxelCount > 0)
                voxelBuf.download(voxels.data(), voxelCount * sizeof(GPUVoxel));

        if (voxelCount == 0)
                Util::Log::error("Voxelizer: no surface voxels generated");

        return voxels;
}
