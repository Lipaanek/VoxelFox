#pragma once

#include <memory>
#include <unordered_map>
#include <type_traits>
#include <utility>

#include "resource.hpp"
#include "../util/util.hpp"

class ResourceManager {
private:
        std::unordered_map<ResourceID, std::shared_ptr<Resource> > m_cache;
        ResourceID m_nextID_ = 1;

public:
        template<typename T, typename Initializer>
        std::shared_ptr<T> create(Initializer &&initialize) {
                static_assert(std::is_base_of_v<Resource, T>);

                auto resource = std::make_shared<T>();
                if (!std::forward<Initializer>(initialize)(*resource)) {
                        Util::Log::error("ResourceManager: failed to create resource");
                        return {};
                }

                resource->m_id = m_nextID_++;
                m_cache.emplace(resource->m_id, resource);
                return resource;
        }

        template<typename T>
        std::shared_ptr<T> load(const ResourceLoadInfo &loadInfo) {
                static_assert(std::is_base_of_v<Resource, T>);

                auto resource = std::make_shared<T>();
                if (!resource->loadFromFile(loadInfo)) {
                        Util::Log::error("ResourceManager: failed to load resource");
                        return {};
                }

                resource->m_id = m_nextID_++;
                m_cache.emplace(resource->m_id, resource);
                return resource;
        }

        void unload(ResourceID id);

        [[nodiscard]] std::shared_ptr<Resource> getResourceByID(const ResourceID id) const {
                const auto it = m_cache.find(id);
                return it == m_cache.end() ? std::shared_ptr<Resource>{} : it->second;
        }

        template<typename T>
        std::shared_ptr<T> getResource(const ResourceID id) const {
                static_assert(std::is_base_of_v<Resource, T>);

                const auto it = m_cache.find(id);
                if (it == m_cache.end())
                        return {};

                return std::dynamic_pointer_cast<T>(it->second);
        }
};
