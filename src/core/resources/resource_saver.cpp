#include "resource_saver.hpp"

#include "resource_types/mesh_resource.hpp"

namespace ResourceSaver {
    void saveMesh(const ResourceID id, const ResourceManager &resourceManager) {
        const auto res = resourceManager.getResource<MeshResource>(id);
        auto refs = res->getRefs();
        // Save to independent file
    }
}
