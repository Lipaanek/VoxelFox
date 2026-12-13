#include "resource_manager.hpp"

void ResourceManager::unload(const ResourceID id) {
        m_cache.erase(id);
}