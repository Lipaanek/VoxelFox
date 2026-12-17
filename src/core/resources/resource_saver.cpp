#include "resource_saver.hpp"

#include "resource_directories.hpp"
#include "../project_settings.hpp"
#include "../file_system/voxelfox_file_handler.hpp"
#include "../util/util.hpp"
#include "resource_types/mesh_resource.hpp"

#include <filesystem>
#include <format>

namespace ResourceSaver {
        void saveMesh(const ResourceID id, const ResourceManager &resourceManager) {
                const auto res = resourceManager.getResource<MeshResource>(id);
                if (!res) {
                        Util::Log::error("Cannot save missing mesh resource");
                        return;
                }

                const MeshAssetRefs &refs = res->getRefs();
                saveMesh(refs.objectFile, refs.materialFile);
        }

        void saveMesh(const Path &objectFile, const Path &materialFile) {
                const auto projectRoot = ProjectSettings::get<std::string>("runtime/project.path");
                if (!projectRoot || projectRoot->empty()) {
                        Util::Log::error("Cannot save mesh resource without an active project");
                        return;
                }

                const std::string fileName = objectFile.stem().string();
                if (fileName.empty()) {
                        Util::Log::error("Cannot save mesh resource without an OBJ file path");
                        return;
                }

                const Path resourceDirectory = ResourceDirectories::getTypeFolder(*projectRoot, "raw").path();
                std::error_code pathError;
                const Path absoluteResourceDirectory = std::filesystem::absolute(resourceDirectory, pathError);
                if (pathError) {
                        Util::Log::error(std::format(
                                "Could not resolve mesh resource directory '{}': {}",
                                resourceDirectory.string(),
                                pathError.message()
                        ));
                        return;
                }

                const auto makeRelativePath = [&absoluteResourceDirectory, &resourceDirectory](const Path &file, Path &relativePath) {
                        std::error_code error;
                        const Path absoluteFile = std::filesystem::absolute(file, error);
                        if (error) {
                                Util::Log::error(std::format(
                                        "Could not resolve mesh asset path '{}': {}",
                                        file.string(),
                                        error.message()
                                ));
                                return false;
                        }

                        relativePath = absoluteFile.lexically_normal().lexically_relative(
                                absoluteResourceDirectory.lexically_normal()
                        );
                        if (relativePath.empty()) {
                                Util::Log::error(std::format(
                                        "Could not make mesh asset path '{}' relative to resource directory '{}'",
                                        file.string(),
                                        resourceDirectory.string()
                                ));
                                return false;
                        }

                        return true;
                };

                Path relativeObjectFile;
                if (!makeRelativePath(objectFile, relativeObjectFile))
                        return;

                Path relativeMaterialFile;
                if (!materialFile.empty() && !makeRelativePath(materialFile, relativeMaterialFile))
                        return;

                Document doc{};
                Section &section = VoxelFoxFileHandler::addSection(doc, "Data");
                VoxelFoxFileHandler::addField(section, {.name = "obj", .fieldValue = {relativeObjectFile.string()}});
                VoxelFoxFileHandler::addField(section, {.name = "mat", .fieldValue = {relativeMaterialFile.string()}});

                VoxelFoxFileHandler::writeFile(
                        Util::File{
                                resourceDirectory / (fileName + ".mesh")
                        },
                        doc
                );
        }
}
