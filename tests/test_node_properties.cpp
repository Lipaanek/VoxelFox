#include "catch_amalgamated.hpp"

#include "nodes/light_3d.hpp"
#include "nodes/mesh_instance_3d.hpp"
#include "nodes/voxel.hpp"
#include "nodes/voxel_model.hpp"

#include <algorithm>
#include <any>
#include <string>

namespace {

const NodePropertyDescriptor* findProperty(const Node& node, const std::string& key) {
    const auto& properties = node.getProperties();
    const auto property = std::find_if(
        properties.begin(),
        properties.end(),
        [&key](const NodePropertyDescriptor& descriptor) {
            return descriptor.key == key;
        }
    );
    return property == properties.end() ? nullptr : &*property;
}

}

TEST_CASE("Node property lists include inherited properties and expose typed accessors") {
    Voxel voxel;

    REQUIRE(findProperty(voxel, "name"));
    REQUIRE(findProperty(voxel, "visible"));
    REQUIRE(findProperty(voxel, "position"));
    REQUIRE(findProperty(voxel, "rotation"));
    REQUIRE(findProperty(voxel, "scale"));
    const NodePropertyDescriptor* meshProperty = findProperty(voxel, "mesh");
    REQUIRE(meshProperty);
    CHECK(meshProperty->flags == NodePropertyFlags::ReadOnly);
    CHECK_FALSE(meshProperty->setValue);
    REQUIRE(findProperty(voxel, "color"));

    const NodePropertyDescriptor* sizeProperty = findProperty(voxel, "size");
    REQUIRE(sizeProperty);
    CHECK(std::any_cast<float>(sizeProperty->getValue(voxel)) == 1.0f);
    CHECK(sizeProperty->setValue(voxel, std::any { 2.5f }));
    CHECK(voxel.getSize() == 2.5f);
    CHECK_FALSE(sizeProperty->setValue(voxel, std::any { std::string { "wrong type" } }));
}

TEST_CASE("Mesh properties expose a mesh resource picker") {
    MeshInstance3D mesh;
    const NodePropertyDescriptor* meshProperty = findProperty(mesh, "mesh");

    REQUIRE(meshProperty);
    CHECK(hasNodePropertyFlag(meshProperty->flags, NodePropertyFlags::ResourcePicker));
    CHECK(meshProperty->resourceType == NodePropertyResourceType::Mesh);
    CHECK(meshProperty->setValue);
}

TEST_CASE("Node subclasses append their properties to the parent list") {
    Light3D light;
    const auto& properties = light.getProperties();

    CHECK(findProperty(light, "name"));
    const NodePropertyDescriptor* positionProperty = findProperty(light, "position");
    REQUIRE(positionProperty);
    CHECK(positionProperty->setValue(light, std::any { glm::vec3 { 1.0f, 2.0f, 3.0f } }));
    CHECK(light.getPosition() == glm::vec3 { 1.0f, 2.0f, 3.0f });
    CHECK(findProperty(light, "light_type"));
    CHECK(findProperty(light, "direction"));
    CHECK(findProperty(light, "energy"));
    CHECK(findProperty(light, "range"));
    CHECK(properties.size() == Node::staticProperties().size() + 3 + 5);

    VoxelModel model;
    const NodePropertyDescriptor* gridSizeProperty = findProperty(model, "grid_size");
    REQUIRE(gridSizeProperty);
    CHECK(gridSizeProperty->flags == NodePropertyFlags::ReadOnly);
    CHECK_FALSE(gridSizeProperty->setValue);
    CHECK(std::any_cast<float>(gridSizeProperty->getValue(model)) == 1.0f);
}
