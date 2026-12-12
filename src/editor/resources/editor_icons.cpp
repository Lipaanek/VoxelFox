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

namespace {
    std::string_view getNodeIconName(const Node* node) {
        if (typeid(*node) == typeid(MeshInstance3D))
            return "mesh_instance3d";
        if (typeid(*node) == typeid(Light3D))
            return "light3d";
        if (typeid(*node) == typeid(VoxelModel))
            return "voxel_model";
        if (typeid(*node) == typeid(Node3D))
            return "node3d";
        return "node";
    }
}

namespace EditorIcons {
    TextureID getIcon(const Node* node) {
        if (!node)
            return 0;

        const std::string iconName(getNodeIconName(node));
        static std::unordered_map<std::string, TextureID> textureCache;
        if (const auto cached = textureCache.find(iconName); cached != textureCache.end())
            return cached->second;

        TextureResourceLoadInfo loadInfo;
        loadInfo.s_resourcePath = std::format("assets/icons/{}.png", iconName);
        const auto texture = i_iconResourceManager.load<TextureResource>(loadInfo);
        const TextureID textureID = texture ? texture->getTextureID() : 0;

        textureCache.emplace(iconName, textureID);
        return textureID;
    }
}