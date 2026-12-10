#include "resource_saver.hpp"

#include "resource_directories.hpp"
#include "../project_settings.hpp"
#include "../file_system/voxelfox_file_handler.hpp"
#include "../util/util.hpp"
#include "resource_types/mesh_resource.hpp"

#include <filesystem>

namespace ResourceSaver {
    void saveMesh(const ResourceID id, const ResourceManager &resourceManager) {
        const auto res = resourceManager.getResource<MeshResource>(id);
        if (!res) {
            Util::Log::error("Cannot save missing mesh resource");
            return;
        }

        const auto projectRoot = ProjectSettings::get<std::string>("runtime/project.path");
        if (!projectRoot || projectRoot->empty()) {
            Util::Log::error("Cannot save mesh resource without an active project");
            return;
        }

        const MeshAssetRefs& refs = res->getRefs();
        const std::string fileName = std::filesystem::path(refs.objectFile).stem().string();
        if (fileName.empty()) {
            Util::Log::error("Cannot save mesh resource without an OBJ file path");
            return;
        }

        Document doc {};
        auto section = VoxelFoxFileHandler::addSection(doc, "Data");
        VoxelFoxFileHandler::addField(section, { .name = "obj", .fieldValue = { refs.objectFile } });
        VoxelFoxFileHandler::addField(section, { .name = "mat", .fieldValue = { refs.materialFile } });

        VoxelFoxFileHandler::writeFile(
            Util::File {
                ResourceDirectories::getTypeFolder(*projectRoot, "raw").path() / (fileName + ".mesh")
            },
            doc
        );
    }
}
