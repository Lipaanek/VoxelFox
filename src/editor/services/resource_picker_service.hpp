#pragma once

#include "service.hpp"
#include "core/resources/resource.hpp"
#include "core/resources/resource_manager.hpp"
#include "nodes/node_properties.hpp"

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class Scene;

struct ResourcePickerEntry {
        Path path;
        std::string name;
};

class ResourcePickerService final : public Service {
private:
        struct Category {
                std::vector<std::string> extensions;
                std::function<std::optional<ResourceID>(
                        ResourceManager &,
                        const Path &
                )> load;
        };

        std::unordered_map<NodePropertyResourceType, Category> m_categories;
        std::unordered_map<std::string, ResourceID> m_idsByPath;
        std::unordered_map<ResourceID, std::string> m_namesByID;
        Scene *m_cachedScene = nullptr;
        mutable bool m_warnedMissingProjectRoot = false;

        void synchronizeScene(Scene *scene);

public:
        explicit ResourcePickerService(EditorContext &editorContext);

        void registerCategory(
                NodePropertyResourceType resourceType,
                std::vector<std::string> extensions,
                std::function<std::optional<ResourceID>(
                        ResourceManager &,
                        const Path &
                )> load
        );

        [[nodiscard]] std::vector<ResourcePickerEntry> list(NodePropertyResourceType resourceType) const;

        [[nodiscard]] std::optional<std::vector<std::string>> supportedExtensions(NodePropertyResourceType resourceType) const;

        [[nodiscard]] std::optional<ResourceID> resolve(NodePropertyResourceType resourceType,const Path &path);

        [[nodiscard]] std::optional<std::string> getName(ResourceID resourceID);
};
