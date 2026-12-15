#pragma once

#include <any>
#include <algorithm>
#include <cstddef>
#include <functional>
#include <string>
#include <typeindex>
#include <type_traits>
#include <utility>
#include <vector>

class Node;

enum class NodePropertyFlags {
        None = 0,
        ReadOnly = 1 << 0,
        ResourcePicker = 1 << 1,
};

enum class NodePropertyResourceType {
        None,
        Mesh,
        Texture,
};

struct NodePropertyDescriptor {
        std::string key;
        std::string label;
        std::type_index valueType{typeid(void)};
        NodePropertyFlags flags = NodePropertyFlags::None;
        NodePropertyResourceType resourceType = NodePropertyResourceType::None;
        std::function<std::any(const Node &)> getValue;
        std::function<bool(Node &, const std::any &)> setValue;
};

inline bool hasNodePropertyFlag(
        const NodePropertyFlags flags,
        const NodePropertyFlags expected
) {
        const auto flagValue = static_cast<unsigned int>(flags);
        const auto expectedValue = static_cast<unsigned int>(expected);
        return (flagValue & expectedValue) != 0;
}

inline void addNodeProperty(
        std::vector<NodePropertyDescriptor> &properties,
        NodePropertyDescriptor property
) {
        const auto existing = std::find_if(
                properties.begin(),
                properties.end(),
                [&property](const NodePropertyDescriptor &current) {
                        return current.key == property.key;
                }
        );

        if (existing == properties.end())
                properties.push_back(std::move(property));
        else
                *existing = std::move(property);
}

template<typename Owner, typename Getter, typename Setter>
NodePropertyDescriptor makeNodeProperty(
        const char *key,
        const char *label,
        Getter getter,
        Setter setter,
        const NodePropertyFlags flags = NodePropertyFlags::None,
        const NodePropertyResourceType resourceType = NodePropertyResourceType::None
) {
        using Value = std::remove_cvref_t<std::invoke_result_t<Getter, const Owner &> >;

        NodePropertyDescriptor descriptor;
        descriptor.key = key;
        descriptor.label = label;
        descriptor.valueType = std::type_index(typeid(Value));
        descriptor.flags = flags;
        descriptor.resourceType = resourceType;
        descriptor.getValue = [getter](const Node &node) -> std::any {
                return std::any(std::invoke(getter, static_cast<const Owner &>(node)));
        };

        if constexpr (!std::is_same_v<std::decay_t<Setter>, std::nullptr_t>) {
                if (!hasNodePropertyFlag(flags, NodePropertyFlags::ReadOnly)) {
                        descriptor.setValue = [setter](Node &node, const std::any &value) {
                                const auto *typedValue = std::any_cast<Value>(&value);
                                if (!typedValue)
                                        return false;

                                std::invoke(setter, static_cast<Owner &>(node), *typedValue);
                                return true;
                        };
                }
        }

        return descriptor;
}

#define NODE_PROPERTY(Type, key, label, getter, setter, flags) \
    makeNodeProperty<Type>(key, label, getter, setter, flags)

#define NODE_RESOURCE_PROPERTY(Type, key, label, getter, setter, resourceType) \
    makeNodeProperty<Type>(key, label, getter, setter, NodePropertyFlags::ResourcePicker, resourceType)

#define NODE_PROPERTIES_ROOT(Type, ...) \
public: \
    static const std::vector<NodePropertyDescriptor>& staticProperties() { \
        static const std::vector<NodePropertyDescriptor> properties { __VA_ARGS__ }; \
        return properties; \
    } \
    virtual const std::vector<NodePropertyDescriptor>& getProperties() const { \
        return Type::staticProperties(); \
    }

#define NODE_PROPERTIES(Type, Parent, ...) \
public: \
    static const std::vector<NodePropertyDescriptor>& staticProperties() { \
        static const std::vector<NodePropertyDescriptor> properties = [] { \
            std::vector<NodePropertyDescriptor> inherited = Parent::staticProperties(); \
            for (NodePropertyDescriptor property : { __VA_ARGS__ }) \
                addNodeProperty(inherited, std::move(property)); \
            return inherited; \
        }(); \
        return properties; \
    } \
    const std::vector<NodePropertyDescriptor>& getProperties() const override { \
        return Type::staticProperties(); \
    }
