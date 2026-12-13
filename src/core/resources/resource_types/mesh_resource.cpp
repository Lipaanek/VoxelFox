#include "mesh_resource.hpp"

#include "../../model_loading/obj_loader.hpp"
#include "../../util/util.hpp"
#include "core/file_system/voxelfox_file_handler.hpp"

#include <filesystem>

bool MeshResource::setup(const MeshData &data) {
        if (data.s_vertices.empty() || data.s_indices.empty()) {
                Util::Log::error("Cannot initialize Mesh Resource without vertices or indices");
                return false;
        }

        this->m_vao.bind();
        this->m_vbo.upload(data.s_vertices.data(), static_cast<GLsizei>(data.s_vertices.size() * sizeof(Vertex)));
        this->m_ebo.upload(data.s_indices.data(), static_cast<GLsizei>(data.s_indices.size() * sizeof(GLuint)));

        this->m_layout3D.upload();
        this->m_indexCount = static_cast<GLsizei>(data.s_indices.size());
        return true;
}

bool MeshResource::loadFromFiles(const MeshAssetRefs &assetRefs) {
        if (assetRefs.objectFile.empty()) {
                Util::Log::error("MeshResource requires an OBJ file path");
                return false;
        }

        ObjLoader loader;
        const MeshData meshData = loader.load(assetRefs.objectFile, assetRefs.materialFile);
        if (!setup(meshData))
                return false;

        m_assetRefs = assetRefs;
        m_path = assetRefs.objectFile;
        return true;
}

bool MeshResource::loadFromFile(const ResourceLoadInfo &loadInfo) {
        const auto *data = dynamic_cast<const MeshResourceLoadInfo *>(&loadInfo);
        if (!data) {
                Util::Log::error("MeshResource received incompatible load info");
                return false;
        }

        if (data->s_resourcePath.empty()) {
                Util::Log::error("MeshResource requires a resource path");
                return false;
        }

        auto file = VoxelFoxFileHandler::readFile(Util::File{data->s_resourcePath});
        auto *section = VoxelFoxFileHandler::getSection(file, "Data");
        if (!section) {
                Util::Log::error("Mesh resource file is missing the Data section");
                return false;
        }

        auto *objFile = VoxelFoxFileHandler::getField(*section, "obj");
        auto *matFile = VoxelFoxFileHandler::getField(*section, "mat");
        if (!objFile || !matFile) {
                Util::Log::error("Mesh resource file is missing obj or mat");
                return false;
        }

        const auto *objFilePath = std::get_if<std::string>(&objFile->fieldValue.value);
        const auto *matFilePath = std::get_if<std::string>(&matFile->fieldValue.value);
        if (!objFilePath || objFilePath->empty() || !matFilePath) {
                Util::Log::error("Mesh resource obj and mat fields must be strings, with a non-empty obj");
                return false;
        }

        const std::filesystem::path resourceDirectory =
                        std::filesystem::path(data->s_resourcePath).parent_path();
        const auto resolveAssetPath = [&resourceDirectory](const std::string &path) {
                if (path.empty())
                        return path;

                std::filesystem::path assetPath(path);
                if (assetPath.is_relative())
                        assetPath = resourceDirectory / assetPath;
                return assetPath.lexically_normal().string();
        };
        const std::string objectFilePath = resolveAssetPath(*objFilePath);
        const std::string materialFilePath = resolveAssetPath(*matFilePath);

        const MeshAssetRefs refs{
                .objectFile = objectFilePath,
                .materialFile = materialFilePath
        };

        if (!loadFromFiles(refs))
                return false;

        this->m_path = data->s_resourcePath;
        return true;
}
