#pragma once

#include "../../core/resources/resource_manager.hpp"
#include "../node_type.hpp"

class Node;

inline ResourceManager i_iconResourceManager{};

using TextureID = unsigned int;

namespace EditorIcons {
        TextureID getIcon(const Node *node);

        TextureID getIcon(SceneNodeType nodeType);
}
