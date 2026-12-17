#include "scene_saver_service.hpp"

#include <algorithm>
#include <any>
#include <cctype>
#include <format>
#include <limits>
#include <optional>
#include <string>
#include <system_error>
#include <typeindex>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

#include "core/lighting/light.hpp"
#include "core/project_settings.hpp"
#include "core/resources/resource.hpp"
#include "core/resources/resource_types/mesh_resource.hpp"
#include "core/resources/resource_types/texture_resource.hpp"
#include "core/scene/scene.hpp"
#include "core/gui/file_picker.hpp"
#include "core/util/util.hpp"
#include "editor/editor_context.hpp"
#include "editor/node_type.hpp"
#include "nodes/light_3d.hpp"
#include "nodes/mesh_instance_3d.hpp"
#include "nodes/node.hpp"
#include "nodes/node3d.hpp"
#include "nodes/node_properties.hpp"
#include "nodes/voxel.hpp"
#include "nodes/voxel_model.hpp"
#include "tinyfiledialogs.h"

namespace {
        constexpr const char *sceneExtension = ".vfscene";

        class SceneSaverError {
        private:
                std::string m_message;

        public:
                explicit SceneSaverError(std::string message)
                        : m_message(std::move(message)) {
                }

                [[nodiscard]] const std::string &message() const {
                        return m_message;
                }
        };

        [[noreturn]] void fail(std::string message) {
                Util::Log::error(message);
                throw SceneSaverError(std::move(message));
        }

        void addProperty(SceneSection &section, const std::string &key, SceneFileValue value) {
                if (!section.s_properties.emplace(key, std::move(value)).second)
                        fail(std::format("Scene property '{}' conflicts with node metadata", key));
        }

        SceneFileValue stringValue(std::string value) {
                return SceneFileValue{.value = std::move(value)};
        }

        SceneFileValue numberValue(const double value) {
                return SceneFileValue{.value = value};
        }

        SceneFileValue vectorValue(const glm::vec3 &vector) {
                return SceneFileValue{
                        .value = SceneFileValue::Array{
                                numberValue(vector.x),
                                numberValue(vector.y),
                                numberValue(vector.z)
                        }
                };
        }

        std::string getNodeTypeName(const Node &node) {
                if (typeid(node) == typeid(VoxelModel))
                        return "VoxelModel";
                if (typeid(node) == typeid(Voxel))
                        return "Voxel";
                if (typeid(node) == typeid(Light3D))
                        return "Light3D";
                if (typeid(node) == typeid(MeshInstance3D))
                        return "MeshInstance3D";
                if (typeid(node) == typeid(Node3D))
                        return "Node3D";
                if (typeid(node) == typeid(Node))
                        return "Node";

                fail("Cannot save an unregistered node type");
        }

        std::shared_ptr<Resource> getResource(const Scene &scene, const ResourceID id) {
                return scene.getResourceManager().getResourceByID(id);
        }

        std::string getResourcePath(const Scene &scene, const ResourceID id, const Path &projectRoot) {
                if (id == 0)
                        return {};

                const std::shared_ptr<Resource> resource = getResource(scene, id);
                if (!resource || resource->getPath().empty())
                        fail(std::format("Cannot save unresolved resource ID {}", id));

                const Path resourcePath(resource->getPath());
                if (!SceneSaverService::isWithinProjectRoot(projectRoot, resourcePath))
                        fail(std::format(
                                "Resource '{}' is outside the project root",
                                resourcePath.string()
                        ));

                std::error_code error;
                const Path canonicalResource = std::filesystem::weakly_canonical(resourcePath, error);
                if (error)
                        fail(std::format("Could not resolve resource path '{}': {}", resourcePath.string(), error.message()));
                const Path canonicalRoot = std::filesystem::weakly_canonical(projectRoot, error);
                if (error)
                        fail(std::format("Could not resolve project path '{}': {}", projectRoot.string(), error.message()));
                const Path relativePath = canonicalResource.lexically_relative(canonicalRoot);
                return relativePath.generic_string();
        }

        SceneFileValue serializeProperty(
                const Node &node,
                const NodePropertyDescriptor &property,
                const Scene &scene,
                const Path &projectRoot
        ) {
                const std::any value = property.getValue(node);

                if (hasNodePropertyFlag(property.flags, NodePropertyFlags::ResourcePicker)) {
                        const auto *resourceID = std::any_cast<ResourceID>(&value);
                        if (!resourceID)
                                fail(std::format(
                                        "Resource property '{}' has an unsupported value type",
                                        property.key
                                ));
                        return stringValue(getResourcePath(scene, *resourceID, projectRoot));
                }

                if (const auto *typedValue = std::any_cast<std::string>(&value))
                        return stringValue(*typedValue);
                if (const auto *typedValue = std::any_cast<bool>(&value))
                        return SceneFileValue{.value = *typedValue};
                if (const auto *typedValue = std::any_cast<int>(&value))
                        return SceneFileValue{.value = *typedValue};
                if (const auto *typedValue = std::any_cast<std::int64_t>(&value)) {
                        if (*typedValue < std::numeric_limits<int>::min() || *typedValue > std::numeric_limits<int>::max())
                                fail(std::format(
                                        "Integer property '{}' is out of the scene format range",
                                        property.key
                                ));
                        return SceneFileValue{.value = static_cast<int>(*typedValue)};
                }
                if (const auto *typedValue = std::any_cast<float>(&value))
                        return numberValue(*typedValue);
                if (const auto *typedValue = std::any_cast<double>(&value))
                        return numberValue(*typedValue);
                if (const auto *typedValue = std::any_cast<glm::vec3>(&value))
                        return vectorValue(*typedValue);
                if (const auto *typedValue = std::any_cast<glm::quat>(&value))
                        return vectorValue(glm::degrees(glm::eulerAngles(*typedValue)));
                if (const auto *typedValue = std::any_cast<LightType>(&value))
                        return stringValue(*typedValue == LightType::Directional ? "Directional" : "Point");

                fail(std::format(
                        "Cannot serialize property '{}' on node '{}'",
                        property.key,
                        node.getName()
                ));
        }

        void serializeNode(
                const Node &node,
                const std::string &parentName,
                const bool root,
                const Scene &scene,
                const Path &projectRoot,
                SceneFile &file,
                std::unordered_set<std::string> &names
        ) {
                if (node.getName().empty() || node.getName() == ".")
                        fail("Cannot save a node with an empty or reserved name");
                if (!names.emplace(node.getName()).second)
                        fail(std::format("Duplicate node name '{}'", node.getName()));

                SceneSection section{
                        .s_name = root ? "Root" : "Node",
                        .s_properties = {}
                };
                addProperty(section, "type", stringValue(getNodeTypeName(node)));
                addProperty(section, "name", stringValue(node.getName()));
                if (!root)
                        addProperty(section, "parent", stringValue(parentName));

                for (const NodePropertyDescriptor &property : node.getProperties()) {
                        if (property.key == "name"
                            || !property.setValue
                            || hasNodePropertyFlag(property.flags, NodePropertyFlags::ReadOnly))
                                continue;

                        addProperty(section, property.key, serializeProperty(node, property, scene, projectRoot));
                }

                file.push_back(std::move(section));
                for (const std::unique_ptr<Node> &child : node.getChildren())
                        serializeNode(*child, node.getName(), false, scene, projectRoot, file, names);
        }

        const SceneFileValue &requiredProperty(const SceneSection &section, const std::string &key) {
                const auto property = section.s_properties.find(key);
                if (property == section.s_properties.end())
                        fail(std::format(
                                "Scene section '{}' is missing required property '{}'",
                                section.s_name,
                                key
                        ));
                return property->second;
        }

        const std::string &stringProperty(const SceneSection &section, const std::string &key) {
                const auto *value = std::get_if<std::string>(&requiredProperty(section, key).value);
                if (!value)
                        fail(std::format("Scene property '{}' must be a string", key));
                return *value;
        }

        double numericValue(const SceneFileValue &value, const std::string &propertyName) {
                if (const auto *number = std::get_if<double>(&value.value))
                        return *number;
                if (const auto *integer = std::get_if<int>(&value.value))
                        return static_cast<double>(*integer);
                fail(std::format("Scene property '{}' must be numeric", propertyName));
        }

        glm::vec3 vectorProperty(const SceneFileValue &value, const std::string &propertyName) {
                if (const auto *vector = std::get_if<Vec3>(&value.value))
                        return glm::vec3(
                                static_cast<float>(vector->x),
                                static_cast<float>(vector->y),
                                static_cast<float>(vector->z)
                        );

                const auto *array = std::get_if<SceneFileValue::Array>(&value.value);
                if (!array || array->size() != 3)
                        fail(std::format(
                                "Scene property '{}' must be a three-element array",
                                propertyName
                        ));
                return glm::vec3(
                        static_cast<float>(numericValue((*array)[0], propertyName)),
                        static_cast<float>(numericValue((*array)[1], propertyName)),
                        static_cast<float>(numericValue((*array)[2], propertyName))
                );
        }

        ResourceID loadResource(
                const SceneFileValue &value,
                const NodePropertyDescriptor &property,
                Scene &scene,
                const Path &projectRoot,
                std::unordered_map<std::string, ResourceID> &loadedResources
        ) {
                const auto *relativePath = std::get_if<std::string>(&value.value);
                if (!relativePath)
                        fail(std::format("Resource property '{}' must be a path", property.key));
                if (relativePath->empty())
                        return 0;

                const Path relativeResourcePath(*relativePath);
                if (relativeResourcePath.is_absolute())
                        fail(std::format("Resource path '{}' must be project-relative", *relativePath));
                const Path resourcePath = (projectRoot / relativeResourcePath).lexically_normal();
                if (!SceneSaverService::isWithinProjectRoot(projectRoot, resourcePath))
                        fail(std::format(
                                "Resource path '{}' is outside the project root",
                                *relativePath
                        ));

                std::error_code canonicalError;
                const Path canonicalPath = std::filesystem::weakly_canonical(resourcePath, canonicalError);
                if (canonicalError)
                        fail(std::format("Could not resolve resource path '{}': {}", resourcePath.string(), canonicalError.message()));
                const std::string normalizedPath = canonicalPath.string();
                if (const auto existing = loadedResources.find(normalizedPath); existing != loadedResources.end())
                        return existing->second;

                ResourceID id = 0;
                if (property.resourceType == NodePropertyResourceType::Mesh) {
                        MeshResourceLoadInfo loadInfo;
                        loadInfo.s_resourcePath = normalizedPath;
                        const auto resource = scene.getResourceManager().load<MeshResource>(loadInfo);
                        if (resource)
                                id = resource->getID();
                } else if (property.resourceType == NodePropertyResourceType::Texture) {
                        TextureResourceLoadInfo loadInfo;
                        loadInfo.s_resourcePath = normalizedPath;
                        const auto resource = scene.getResourceManager().load<TextureResource>(loadInfo);
                        if (resource)
                                id = resource->getID();
                } else {
                        fail(std::format(
                                "Unsupported resource type for property '{}'",
                                property.key
                        ));
                }

                if (id == 0)
                        fail(std::format("Could not load resource '{}'", normalizedPath));
                loadedResources.emplace(normalizedPath, id);
                return id;
        }

        std::any deserializeProperty(
                const SceneFileValue &value,
                const NodePropertyDescriptor &property,
                Scene &scene,
                const Path &projectRoot,
                std::unordered_map<std::string, ResourceID> &loadedResources
        ) {
                if (hasNodePropertyFlag(property.flags, NodePropertyFlags::ResourcePicker))
                        return std::any(loadResource(value, property, scene, projectRoot, loadedResources));

                if (property.valueType == std::type_index(typeid(std::string))) {
                        const auto *typedValue = std::get_if<std::string>(&value.value);
                        if (!typedValue)
                                fail(std::format("Scene property '{}' must be a string", property.key));
                        return std::any(*typedValue);
                }
                if (property.valueType == std::type_index(typeid(bool))) {
                        const auto *typedValue = std::get_if<bool>(&value.value);
                        if (!typedValue)
                                fail(std::format("Scene property '{}' must be a boolean", property.key));
                        return std::any(*typedValue);
                }
                if (property.valueType == std::type_index(typeid(int))) {
                        const auto *typedValue = std::get_if<int>(&value.value);
                        if (!typedValue)
                                fail(std::format("Scene property '{}' must be an integer", property.key));
                        return std::any(*typedValue);
                }
                if (property.valueType == std::type_index(typeid(std::int64_t))) {
                        const auto *typedValue = std::get_if<int>(&value.value);
                        if (!typedValue)
                                fail(std::format("Scene property '{}' must be an integer", property.key));
                        return std::any(static_cast<std::int64_t>(*typedValue));
                }
                if (property.valueType == std::type_index(typeid(float)))
                        return std::any(static_cast<float>(numericValue(value, property.key)));
                if (property.valueType == std::type_index(typeid(double)))
                        return std::any(numericValue(value, property.key));
                if (property.valueType == std::type_index(typeid(glm::vec3)))
                        return std::any(vectorProperty(value, property.key));
                if (property.valueType == std::type_index(typeid(glm::quat)))
                        return std::any(glm::quat(glm::radians(vectorProperty(value, property.key))));
                if (property.valueType == std::type_index(typeid(LightType))) {
                        const auto *name = std::get_if<std::string>(&value.value);
                        if (!name)
                                fail(std::format("Scene property '{}' must be a light type name", property.key));
                        if (*name == "Directional")
                                return std::any(LightType::Directional);
                        if (*name == "Point")
                                return std::any(LightType::Point);
                        fail(std::format("Unknown light type '{}'", *name));
                }

                fail(std::format(
                        "Cannot deserialize property '{}' on node",
                        property.key
                ));
        }

        std::unique_ptr<Node> createNode(const std::string &typeName) {
                for (const SceneNodeTypeInfo &type : getSceneNodeTypes()) {
                        if (type.name == typeName)
                                return createSceneNode(type.type);
                }
                fail(std::format("Unknown scene node type '{}'", typeName));
        }

        const NodePropertyDescriptor *findProperty(const Node &node, const std::string &key) {
                const auto &properties = node.getProperties();
                const auto found = std::ranges::find_if(
                        properties,
                        [&key](const NodePropertyDescriptor &property) {
                                return property.key == key;
                        }
                );
                return found == properties.end() ? nullptr : &*found;
        }

        void applyProperties(
                Node &node,
                const SceneSection &section,
                Scene &scene,
                const Path &projectRoot,
                std::unordered_map<std::string, ResourceID> &loadedResources
        ) {
                for (const auto &[key, value] : section.s_properties) {
                        if (key == "type" || key == "name" || key == "parent")
                                continue;

                        const NodePropertyDescriptor *property = findProperty(node, key);
                        if (!property || !property->setValue
                            || hasNodePropertyFlag(property->flags, NodePropertyFlags::ReadOnly))
                                fail(std::format(
                                        "Scene property '{}' is not editable on node '{}'",
                                        key,
                                        node.getName()
                                ));

                        const std::any decoded = deserializeProperty(
                                value,
                                *property,
                                scene,
                                projectRoot,
                                loadedResources
                        );
                        if (!property->setValue(node, decoded))
                                fail(std::format(
                                        "Could not apply scene property '{}' on node '{}'",
                                        key,
                                        node.getName()
                                ));
                }
        }

        std::optional<Path> getProjectRoot() {
                const auto configuredRoot = ProjectSettings::get<std::string>("runtime/project.path");
                if (!configuredRoot || configuredRoot->empty()) {
                        Util::Log::error("SceneSaver: no active project root is configured");
                        return std::nullopt;
                }

                const Path root(*configuredRoot);
                std::error_code error;
                if (!std::filesystem::is_directory(root, error) || error) {
                        Util::Log::error(std::format("SceneSaver: project root '{}' is not a directory", root.string()));
                        return std::nullopt;
                }
                return root;
        }

        void showError(const std::string &message) {
                tinyfd_messageBox("Scene", message.c_str(), "ok", "error", 1);
        }

        void reportError(const std::string &message) {
                Util::Log::error(message);
                showError(message);
        }

        std::string lowercase(std::string value) {
                std::ranges::transform(value, value.begin(), [](const unsigned char character) {
                        return static_cast<char>(std::tolower(character));
                });
                return value;
        }

        std::optional<Path> promptSavePath(const Scene &scene, const Path &projectRoot, const Path &currentPath) {
                const Path initialFolder = currentPath.empty() ? projectRoot : currentPath.parent_path();
                const char *selectedFolder = tinyfd_selectFolderDialog(
                        "Select Scene Folder",
                        initialFolder.string().c_str()
                );
                if (!selectedFolder)
                        return std::nullopt;

                const Path folder(selectedFolder);
                std::error_code folderError;
                const bool folderIsDirectory = std::filesystem::is_directory(folder, folderError);
                if (folderError) {
                        reportError(std::format("Could not inspect scene folder '{}': {}", folder.string(), folderError.message()));
                        return std::nullopt;
                }
                if (!folderIsDirectory || !SceneSaverService::isWithinProjectRoot(projectRoot, folder)) {
                        reportError("The scene folder must be inside the active project.");
                        return std::nullopt;
                }

                const std::string defaultName = currentPath.empty()
                        ? scene.getRoot()->getName()
                        : currentPath.stem().string();

                const char *enteredName = tinyfd_inputBox("Save Scene", "Scene name", defaultName.c_str());
                if (!enteredName)
                        return std::nullopt;

                std::string name(enteredName);
                if (name.empty() || name == "." || name == ".." || name.find_first_of("/\\") != std::string::npos) {
                        reportError("The scene name must be a non-empty file name.");
                        return std::nullopt;
                }
                if (lowercase(Path(name).extension().string()) != sceneExtension)
                        name += sceneExtension;

                return folder / name;
        }
}

SceneSaverService::SceneSaverService(EditorContext &editorContext)
        : Service(editorContext) {
}

bool SceneSaverService::isWithinProjectRoot(const Path &projectRoot, const Path &path) {
        std::error_code error;
        const Path canonicalRoot = std::filesystem::weakly_canonical(projectRoot, error);
        if (error)
                return false;

        const Path candidate = path.is_absolute() ? path : projectRoot / path;
        const Path canonicalPath = std::filesystem::weakly_canonical(candidate, error);
        if (error)
                return false;

        const Path relative = canonicalPath.lexically_relative(canonicalRoot);
        if (relative.empty())
                return canonicalPath == canonicalRoot;
        if (relative.is_absolute())
                return false;

        for (const Path &component : relative) {
                if (component == "..")
                        return false;
        }
        return true;
}

SceneFile SceneSaverService::serializeScene(const Scene &scene, const Path &projectRoot) {
        const Node *root = scene.getRoot();
        if (!root)
                fail("Cannot save a scene without a root node");
        std::error_code error;
        const bool projectIsDirectory = std::filesystem::is_directory(projectRoot, error);
        if (error)
                fail(std::format("Could not inspect project root '{}': {}", projectRoot.string(), error.message()));
        if (!projectIsDirectory)
                fail("Cannot save a scene without a valid project root");

        SceneFile file;
        std::unordered_set<std::string> names;
        serializeNode(*root, {}, true, scene, projectRoot, file, names);
        return file;
}

std::unique_ptr<Scene> SceneSaverService::deserializeScene(const SceneFile &file, const Path &projectRoot) {
        if (file.empty() || file.front().s_name != "Root")
                fail("Scene file must start with a Root section");
        std::error_code error;
        const bool projectIsDirectory = std::filesystem::is_directory(projectRoot, error);
        if (error)
                fail(std::format("Could not inspect project root '{}': {}", projectRoot.string(), error.message()));
        if (!projectIsDirectory)
                fail("Cannot load a scene without a valid project root");

        std::unordered_set<std::string> names;
        const SceneSection &rootSection = file.front();
        const std::string rootName = stringProperty(rootSection, "name");
        if (rootName.empty() || rootName == "." || !names.emplace(rootName).second)
                fail("Scene root has an invalid or duplicate name");
        if (rootSection.s_properties.contains("parent"))
                fail("Scene root cannot have a parent");

        std::unique_ptr<Node> root = createNode(stringProperty(rootSection, "type"));
        root->setName(rootName);

        auto scene = std::make_unique<Scene>();
        std::unordered_map<std::string, Node *> nodesByName{
                {rootName, root.get()}
        };
        std::unordered_map<std::string, ResourceID> loadedResources;
        applyProperties(*root, rootSection, *scene, projectRoot, loadedResources);

        for (std::size_t index = 1; index < file.size(); ++index) {
                const SceneSection &section = file[index];
                if (section.s_name != "Node")
                        fail(std::format(
                                "Unexpected scene section '{}' at index {}",
                                section.s_name,
                                index
                        ));

                const std::string name = stringProperty(section, "name");
                if (name.empty() || name == "." || !names.emplace(name).second)
                        fail(std::format("Scene has an invalid or duplicate node name '{}'", name));

                const std::string parentName = stringProperty(section, "parent");
                const auto parent = nodesByName.find(parentName == "." ? rootName : parentName);
                if (parent == nodesByName.end())
                        fail(std::format(
                                "Parent '{}' must appear before node '{}' in the scene file",
                                parentName,
                                name
                        ));

                std::unique_ptr<Node> node = createNode(stringProperty(section, "type"));
                node->setName(name);
                Node *nodePointer = node.get();
                parent->second->addChild(std::move(node));
                nodesByName.emplace(name, nodePointer);
                applyProperties(*nodePointer, section, *scene, projectRoot, loadedResources);
        }

        scene->setRoot(std::move(root));
        return scene;
}

void SceneSaverService::saveScene(const bool saveAs) {
        Scene *scene = m_editorContext.s_sceneManager.getCurrentScene();
        if (!scene || !scene->getRoot()) {
                Util::Log::warning("SceneSaver: there is no scene to save");
                return;
        }
        if (scene != m_pathScene) {
                m_pathScene = scene;
                m_savedScenePath.clear();
        }

        const std::optional<Path> projectRoot = getProjectRoot();
        if (!projectRoot)
                return;

        Path targetPath = m_savedScenePath;
        if (saveAs || targetPath.empty()) {
                const std::optional<Path> selectedPath = promptSavePath(*scene, *projectRoot, targetPath);
                if (!selectedPath)
                        return;
                targetPath = *selectedPath;
        }

        if (!isWithinProjectRoot(*projectRoot, targetPath)) {
                reportError("The scene file must be inside the active project.");
                return;
        }
        const bool confirmOverwrite = saveAs || m_savedScenePath.empty();
        std::error_code targetError;
        const bool targetExists = std::filesystem::exists(targetPath, targetError);
        if (targetError) {
                reportError(std::format("Could not inspect scene file '{}': {}", targetPath.string(), targetError.message()));
                return;
        }
        if (confirmOverwrite && targetExists && tinyfd_messageBox(
                    "Overwrite Scene",
                    "A scene with this name already exists. Overwrite it?",
                    "yesno",
                    "warning",
                    0
            ) != 1)
                return;

        try {
                SceneFileHandler(Util::File(targetPath)).write(serializeScene(*scene, *projectRoot));
                m_savedScenePath = targetPath;
                m_pathScene = scene;
                Util::Log::log(std::format("Saved scene: {}", targetPath.string()));
        } catch (const SceneSaverError &error) {
                showError(error.message());
        } catch (const std::exception &error) {
                reportError(std::format("Could not save scene: {}", error.what()));
        }
}

void SceneSaverService::openScene() {
        const std::optional<Path> projectRoot = getProjectRoot();
        if (!projectRoot)
                return;

        const std::string filter = std::string("*") + sceneExtension;
        const char *selectedFile = FilePicker("Open Scene")
                .setFilterDescription("VoxelFox scenes")
                .setFilters({filter.c_str()})
                .open();
        if (!selectedFile)
                return;

        const Path scenePath(selectedFile);
        if (!isWithinProjectRoot(*projectRoot, scenePath)) {
                reportError("The scene file must be inside the active project.");
                return;
        }

        try {
                SceneFileHandler handler{Util::File(scenePath)};
                std::unique_ptr<Scene> scene = deserializeScene(handler.read(), *projectRoot);
                m_editorContext.s_sceneManager.setScene(std::move(scene));
                m_pathScene = m_editorContext.s_sceneManager.getCurrentScene();
                m_savedScenePath = scenePath;
                Util::Log::log(std::format("Opened scene: {}", scenePath.string()));
        } catch (const SceneSaverError &error) {
                showError(error.message());
        } catch (const std::exception &error) {
                reportError(std::format("Could not open scene: {}", error.what()));
        }
}

void SceneSaverService::update() {
        const bool openRequested = m_editorContext.s_windowStates.s_openScene;
        const bool saveAsRequested = m_editorContext.s_windowStates.s_saveSceneAs;
        const bool saveRequested = m_editorContext.s_windowStates.s_saveScene;
        m_editorContext.s_windowStates.s_openScene = false;
        m_editorContext.s_windowStates.s_saveSceneAs = false;
        m_editorContext.s_windowStates.s_saveScene = false;

        if (openRequested)
                openScene();
        else if (saveAsRequested)
                saveScene(true);
        else if (saveRequested)
                saveScene(false);
}
