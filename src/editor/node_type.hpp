#pragma once

#include <memory>
#include <optional>
#include <span>
#include <string_view>

class Node;

enum class SceneNodeType {
        Node,
        Node3D,
        MeshInstance3D,
        Light3D,
        Voxel,
        VoxelModel
};

struct SceneNodeTypeInfo {
        SceneNodeType type;
        std::string_view name;
        std::optional<SceneNodeType> parent;
        std::string_view iconName;

        std::unique_ptr<Node> (*create)();
};

std::span<const SceneNodeTypeInfo> getSceneNodeTypes();

const SceneNodeTypeInfo *findSceneNodeTypeInfo(SceneNodeType type);

std::unique_ptr<Node> createSceneNode(SceneNodeType type);
