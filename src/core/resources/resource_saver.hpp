#pragma once

#include "resource.hpp"
#include "resource_manager.hpp"

#include <filesystem>

namespace ResourceSaver {
        void saveMesh(const ResourceID id, const ResourceManager &resourceManager);

        void saveMesh(const std::filesystem::path &objectFile, const std::filesystem::path &materialFile);
}
