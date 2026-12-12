#pragma once

#include "../../core/resources/resource_manager.hpp"

class Node;

inline ResourceManager i_iconResourceManager {};

using TextureID = unsigned int;

namespace EditorIcons {
    TextureID getIcon(const Node* node);
}
