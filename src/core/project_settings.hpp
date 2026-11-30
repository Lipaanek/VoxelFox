#pragma once

#include <any>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "util/event_bus.hpp"

//
// // Read
// int msaa = ProjectSettings::get<int>(
//     "rendering/anti_aliasing/msaa"
// );
//
// // Modify
// ProjectSettings::set(
//     "rendering/anti_aliasing/msaa",
//     8
// );
//

struct SettingsDescriptor {
    std::string s_registryName {};
    std::string s_sectionName {};
    std::string s_displayName {};

    std::any s_value {};
};

struct SettingsChangedEvent : Util::Event {
    std::any s_value;

    explicit SettingsChangedEvent(std::any value) : s_value(std::move(value)) {}
};

inline Util::EventBus engineBus {};

inline std::vector<SettingsDescriptor> runtimeRegistry {};

namespace ProjectSettings {
    template<typename T>
    std::optional<T> get(const std::string& registryName);

    void set(const std::string& registryName, const SettingsDescriptor& _descriptor);
}

struct SettingsRegistrar {
    SettingsRegistrar(
        const std::string& registry,
        const std::string& section,
        const std::string& display,
        std::any value
    ) {
        ProjectSettings::set(registry, SettingsDescriptor{
            registry, section, display, std::move(value)
        });
    }
};

#define CONCAT_IMPL(a, b) a##b
#define CONCAT(a, b) CONCAT_IMPL(a, b)

#define SETTINGS(registry, section, display, value) \
    static SettingsRegistrar CONCAT(settings_, __LINE__)( \
        registry, section, display, value \
    )

// Registering default settings
//
// prs = project settings
SETTINGS("prs/window.width", "Graphics", "Window Width", 1920);
SETTINGS("prs/window.height", "Graphics", "Window Height", 1080);