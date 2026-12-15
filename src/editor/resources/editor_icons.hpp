#pragma once

#include "../../core/resources/resource_manager.hpp"
#include "../node_type.hpp"

class Node;

inline ResourceManager i_iconResourceManager{};

using TextureID = unsigned int;

namespace EditorIcons {
        TextureID getIconByNode(const Node *node);

        TextureID getIconByNodeType(SceneNodeType nodeType);

        TextureID getIconByName(const std::string& iconName);
}
