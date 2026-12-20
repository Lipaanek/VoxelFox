#include "resource_picker_service.hpp"

#include "core/project_settings.hpp"
#include "core/resources/resource_directories.hpp"
#include "core/resources/resource_types/mesh_resource.hpp"
#include "core/resources/resource_types/texture_resource.hpp"
#include "core/scene/scene.hpp"
#include "core/util/util.hpp"
#include "editor/editor_context.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_map>

#include "nodes/mesh_instance_3d.hpp"

namespace {
        std::string toLower(std::string value) {
                std::transform(
                        value.begin(),
                        value.end(),
                        value.begin(),
                        [](const unsigned char character) {
                                return static_cast<char>(std::tolower(character));
                        }
                );
                return value;
        }
}

ResourcePickerService::ResourcePickerService(EditorContext &editorContext)
        : Service(editorContext) {
        registerCategory(
                NodePropertyResourceType::Mesh,
                { ".mesh" },
                [](ResourceManager &manager, const Path &path)
                        -> std::optional<ResourceID> {
                        MeshResourceLoadInfo loadInfo;
                        loadInfo.s_resourcePath = path.string();
                        const auto resource = manager.load<MeshResource>(loadInfo);
                        return resource ? std::optional<ResourceID>(resource->getID()) : std::nullopt;
                }
        );
        registerCategory(
                NodePropertyResourceType::Texture,
                { ".png", ".jpg", ".jpeg", ".bmp", ".tga" },
                [](ResourceManager &manager, const Path &path)
                        -> std::optional<ResourceID> {
                        TextureResourceLoadInfo loadInfo;
                        loadInfo.s_resourcePath = path.string();
                        const auto resource = manager.load<TextureResource>(loadInfo);
                        return resource ? std::optional<ResourceID>(resource->getID()) : std::nullopt;
                }
        );
}

void ResourcePickerService::registerCategory(
        const NodePropertyResourceType resourceType,
        std::vector<std::string> extensions,
        std::function<std::optional<ResourceID>(
                ResourceManager &,
                const Path &
        )> load
) {
        for (std::string &extension: extensions)
                extension = toLower(extension);

        m_categories.insert_or_assign(
                resourceType,
                Category{ .extensions = std::move(extensions), .load = std::move(load) }
        );
}

void ResourcePickerService::synchronizeScene(Scene *scene) {
        if (scene == m_cachedScene)
                return;

        m_cachedScene = scene;
        m_idsByPath.clear();
        m_namesByID.clear();
}

std::vector<ResourcePickerEntry> ResourcePickerService::list(
        const NodePropertyResourceType resourceType
) const {
        const auto category = m_categories.find(resourceType);
        if (category == m_categories.end())
                return {};

        const auto projectRoot = ProjectSettings::get<std::string>("runtime/project.path");
        if (!projectRoot || projectRoot->empty()) {
                if (!m_warnedMissingProjectRoot) {
                        Util::Log::error("ResourcePicker: no active project root is configured");
                        m_warnedMissingProjectRoot = true;
                }
                return {};
        }
        m_warnedMissingProjectRoot = false;

        const Path rawFolder = ResourceDirectories::getRawFolder(*projectRoot).path();
        if (!std::filesystem::is_directory(rawFolder))
                return {};

        std::vector<ResourcePickerEntry> entries;
        std::error_code error;
        for (const auto &directoryEntry: std::filesystem::directory_iterator(rawFolder, error)) {
                if (error)
                        break;

                if (!directoryEntry.is_regular_file())
                        continue;

                const std::string extension =
                        toLower(directoryEntry.path().extension().string());
                if (std::ranges::find(category->second.extensions, extension) == category->second.extensions.end()) {
                        continue;
                }

                entries.push_back(ResourcePickerEntry{
                        .path = directoryEntry.path(),
                        .name = directoryEntry.path().filename().string(),
                });
        }
        if (error)
                Util::Log::error("ResourcePicker: failed while enumerating '" + rawFolder.string() + "'");

        std::ranges::sort(entries
                          ,
                          [](const ResourcePickerEntry &left, const ResourcePickerEntry &right) {
                                  return left.name < right.name;
                          }
        );
        return entries;
}

std::optional<std::vector<std::string>> ResourcePickerService::supportedExtensions(const NodePropertyResourceType resourceType) const {
        const auto category = m_categories.find(resourceType);
        if (category == m_categories.end())
                return std::nullopt;

        return category->second.extensions;
}

std::optional<ResourceID> ResourcePickerService::resolve(
        const NodePropertyResourceType resourceType,
        const Path &path
) {
        Scene *scene = m_editorContext.s_sceneManager.getCurrentScene();

        if (!scene)
                return std::nullopt;

        synchronizeScene(scene);

        const auto selected = m_editorContext.s_selectionManager.selectedNode(*scene);
        if (path == "") {
                if (auto *meshNode = dynamic_cast<MeshInstance3D*>(selected)) {
                        meshNode->setMesh(0);

                        return 0;
                }
        }


        const std::string pathString = path.lexically_normal().string();
        const auto cached = m_idsByPath.find(pathString);
        if (cached != m_idsByPath.end())
                return cached->second;

        ResourceManager &resourceManager = scene->getResourceManager();
        const auto category = m_categories.find(resourceType);
        if (category == m_categories.end() || !category->second.load)
                return std::nullopt;

        const auto loadedID = category->second.load(resourceManager, path);
        if (!loadedID || *loadedID == 0) {
                Util::Log::error("ResourcePicker: could not load '" + pathString + "'");
                return std::nullopt;
        }

        m_idsByPath.emplace(pathString, *loadedID);
        m_namesByID.emplace(*loadedID, path.filename().string());
        return loadedID;
}

std::optional<std::string> ResourcePickerService::getName(const ResourceID resourceID) {
        if (resourceID == 0)
                return std::nullopt;

        Scene *scene = m_editorContext.s_sceneManager.getCurrentScene();
        synchronizeScene(scene);

        const auto name = m_namesByID.find(resourceID);
        if (name != m_namesByID.end())
                return name->second;

        if (!scene)
                return std::nullopt;

        const auto resource = scene->getResourceManager().getResourceByID(resourceID);
        if (!resource)
                return std::nullopt;

        if (!resource->getPath().empty())
                return Path(resource->getPath()).filename().string();

        if (const auto *mesh = dynamic_cast<const MeshResource *>(resource.get())) {
                const auto *refs = dynamic_cast<const MeshAssetRefs *>(&mesh->getRefs());
                if (refs && !refs->objectFile.empty())
                        return Path(refs->objectFile).stem().string();
        }

        return std::nullopt;
}
