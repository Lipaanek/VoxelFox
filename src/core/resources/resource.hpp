#pragma once

#include <string>

using ResourceID = unsigned int;

struct ResourceLoadInfo {
        virtual ~ResourceLoadInfo() = default;
};

struct AssetRefs {
};

class Resource {
public:
        virtual ~Resource() = default;

        virtual bool loadFromFile(const ResourceLoadInfo &loadInfo) = 0;

        [[nodiscard]] ResourceID getID() const { return m_id; }
        [[nodiscard]] const std::string &getPath() const { return m_path; }
        [[nodiscard]] virtual const AssetRefs &getRefs() const { return m_assetRefs; }

protected:
        ResourceID m_id = 0;
        std::string m_path;

        AssetRefs m_assetRefs;

private:
        friend class ResourceManager;
};