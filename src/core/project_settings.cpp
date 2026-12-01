#include "project_settings.hpp"

#include <algorithm>
#include <any>

#include "util/util.hpp"

SettingsDescriptor* getDescriptor(const std::string& registryName) {
    const auto it = std::ranges::find_if(runtimeRegistry,
        [&registryName](const SettingsDescriptor& entry) {
            return entry.s_registryName == registryName;
        }
    );

    if (it != runtimeRegistry.end()) {
        return &(*it);
    }

    return nullptr;
}

namespace ProjectSettings {
    template<typename T>
    std::optional<T> get(const std::string& registryName) {
        auto* descriptor = getDescriptor(registryName);

        if (!descriptor)
            return std::nullopt;

        const auto* value = std::any_cast<T>(&descriptor->s_value);

        if (!value)
            return std::nullopt;

        return *value;
    }

    std::string getPrefix(const std::string& registryName) {
        const auto pos = registryName.find('/');

        if (pos == std::string::npos)
            return "";

        return registryName.substr(0, pos + 1);
    }

    std::vector<SettingsDescriptor*> getByPrefix(const std::string& prefix) {
        if (prefix.empty() || prefix.back() != '/') {
            Util::Log::error("Prefix must end by '/'");

            return {};
        }

        std::vector<SettingsDescriptor*> result;

        for (auto& descriptor : runtimeRegistry) {
            if (descriptor.s_registryName.compare(0, prefix.size(), prefix) == 0) {
                result.push_back(&descriptor);
            }
        }

        return result;
    }

    void set(const std::string& registryName, const SettingsDescriptor& _descriptor) {
        auto* descriptor = getDescriptor(registryName);

        if (!descriptor) {
            runtimeRegistry.push_back(_descriptor);
            descriptor = &runtimeRegistry.back();
        }
        else if (typeid(descriptor->s_value.value) != typeid(_descriptor.s_value.value)) {
            Util::Log::warning("Type mismatch when setting: " + registryName);
            return;
        }
        else {
            descriptor->s_value = _descriptor.s_value;
        }

        engineBus.emit(descriptor->s_registryName, SettingsChangedEvent(descriptor->s_registryName));
        engineBus.emit("prefix.settings.changed." + ProjectSettings::getPrefix(descriptor->s_registryName),
            PrefixGroupSettingsChangedEvent(descriptor->s_registryName));
    }
}
