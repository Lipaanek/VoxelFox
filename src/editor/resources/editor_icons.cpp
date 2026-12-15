#include "editor_icons.hpp"

#include "../../nodes/light_3d.hpp"
#include "../../nodes/mesh_instance_3d.hpp"
#include "../../nodes/node3d.hpp"
#include "../../nodes/voxel_model.hpp"

#include <format>
#include <string>
#include <string_view>
#include <typeinfo>
#include <unordered_map>

#include "../../core/resources/resource_types/texture_resource.hpp"
#include "nodes/voxel.hpp"

namespace {
        TextureID loadIcon(std::string_view iconName) {
                static std::unordered_map<std::string, TextureID> textureCache;
                const std::string key(iconName);
                if (const auto cached = textureCache.find(key); cached != textureCache.end())
                        return cached->second;

                TextureResourceLoadInfo loadInfo;
                loadInfo.s_resourcePath = std::format("assets/icons/{}.png", iconName);
                const auto texture = i_iconResourceManager.load<TextureResource>(loadInfo);
                const TextureID textureID = texture ? texture->getTextureID() : 0;

                textureCache.emplace(key, textureID);
                return textureID;
        }

        std::string_view getNodeIconName(const Node *node) {
                if (typeid(*node) == typeid(MeshInstance3D))
                        return "mesh_instance3d";
                if (typeid(*node) == typeid(Light3D))
                        return "light3d";
                if (typeid(*node) == typeid(VoxelModel))
                        return "voxel_model";
                if (typeid(*node) == typeid(Node3D))
                        return "node3d";
                if (typeid(*node) == typeid(Voxel))
                        return "voxel";
                return "node";
        }
}

namespace EditorIcons {
        TextureID getIconByNode(const Node *node) {
                if (!node)
                        return 0;

                return loadIcon(getNodeIconName(node));
        }

        TextureID getIconByNodeType(const SceneNodeType nodeType) {
                const SceneNodeTypeInfo *info = findSceneNodeTypeInfo(nodeType);

                return info ? loadIcon(info->iconName) : loadIcon("node");
        }

        TextureID getIconByName(const std::string& iconName) {
                return loadIcon(iconName);
        }
}