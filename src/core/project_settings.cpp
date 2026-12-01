#include "project_settings.hpp"

#include <algorithm>
#include <any>

#include "util/util.hpp"

static SettingsDescriptor* getDescriptor(const std::string& registryName) {
    const auto it = std::ranges::find_if(projectRuntimeRegistry,
        [&registryName](const SettingsDescriptor& entry) {
            return entry.s_registryName == registryName;
        }
    );

    if (it != projectRuntimeRegistry.end()) {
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

        const auto* value = std::get_if<T>(&descriptor->s_value.value);

        if (!value)
            return std::nullopt;

        return *value;
    }

    template std::optional<int> get<int>(const std::string&);
    template std::optional<bool> get<bool>(const std::string&);
    template std::optional<double> get<double>(const std::string&);
    template std::optional<std::string> get<std::string>(const std::string&);
    template std::optional<Vec3> get<Vec3>(const std::string&);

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

        for (auto& descriptor : projectRuntimeRegistry) {
            if (descriptor.s_registryName.compare(0, prefix.size(), prefix) == 0) {
                result.push_back(&descriptor);
            }
        }

        return result;
    }

    void set(const std::string& registryName, const SettingsDescriptor& _descriptor) {
        auto* descriptor = getDescriptor(registryName);

        if (!descriptor) {
            projectRuntimeRegistry.push_back(_descriptor);
            descriptor = &projectRuntimeRegistry.back();
        }
        else if (typeid(descriptor->s_value.value) != typeid(_descriptor.s_value.value)) {
            Util::Log::warning("Type mismatch when setting: " + registryName);
            return;
        }
        else {
            descriptor->s_value = _descriptor.s_value;
        }

        engineBus.emit(descriptor->s_registryName, SettingsChangedEvent(descriptor->s_registryName));
        engineBus.emit("p_prefix.settings.changed." + ProjectSettings::getPrefix(descriptor->s_registryName),
            PrefixGroupSettingsChangedEvent(descriptor->s_registryName));
    }
}
