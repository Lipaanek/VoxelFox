#include "node_type.hpp"

#include <array>

#include "../nodes/light_3d.hpp"
#include "../nodes/mesh_instance_3d.hpp"
#include "../nodes/node.hpp"
#include "../nodes/node3d.hpp"
#include "../nodes/voxel.hpp"
#include "../nodes/voxel_model.hpp"

namespace {
        template<typename TNode>
        std::unique_ptr<Node> createNode() {
                return std::make_unique<TNode>();
        }

        const std::array nodeTypes{
                SceneNodeTypeInfo{
                        SceneNodeType::Node,
                        "Node",
                        std::nullopt,
                        "node",
                        &createNode<Node>
                },
                SceneNodeTypeInfo{
                        SceneNodeType::Node3D,
                        "Node3D",
                        SceneNodeType::Node,
                        "node3d",
                        &createNode<Node3D>
                },
                SceneNodeTypeInfo{
                        SceneNodeType::MeshInstance3D,
                        "MeshInstance3D",
                        SceneNodeType::Node3D,
                        "mesh_instance3d",
                        &createNode<MeshInstance3D>
                },
                SceneNodeTypeInfo{
                        SceneNodeType::Light3D,
                        "Light3D",
                        SceneNodeType::Node3D,
                        "light3d",
                        &createNode<Light3D>
                },
                SceneNodeTypeInfo{
                        SceneNodeType::Voxel,
                        "Voxel",
                        SceneNodeType::MeshInstance3D,
                        "voxel",
                        &createNode<Voxel>
                },
                SceneNodeTypeInfo{
                        SceneNodeType::VoxelModel,
                        "VoxelModel",
                        SceneNodeType::MeshInstance3D,
                        "voxel_model",
                        &createNode<VoxelModel>
                }
        };
}

std::span<const SceneNodeTypeInfo> getSceneNodeTypes() {
        return nodeTypes;
}

const SceneNodeTypeInfo *findSceneNodeTypeInfo(const SceneNodeType type) {
        for (const SceneNodeTypeInfo &nodeType: nodeTypes) {
                if (nodeType.type == type)
                        return &nodeType;
        }

        return nullptr;
}

std::unique_ptr<Node> createSceneNode(const SceneNodeType type) {
        const SceneNodeTypeInfo *nodeType = findSceneNodeTypeInfo(type);
        return nodeType ? nodeType->create() : nullptr;
}
