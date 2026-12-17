#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <cstdint>

#include "file_system/voxelfox_file_handler.hpp"
#include "util/event_bus.hpp"

enum class SettingsFlags : uint32_t {
        None = 0,
        Multiline = 1 << 0,
        ReadOnly = 1 << 1,
        Hidden = 1 << 2,
        Disabled = 1 << 3,
};

constexpr SettingsFlags operator|(SettingsFlags a, SettingsFlags b) {
        return static_cast<SettingsFlags>(
                static_cast<uint32_t>(a) |
                static_cast<uint32_t>(b)
        );
}

constexpr SettingsFlags operator&(SettingsFlags a, SettingsFlags b) {
        return static_cast<SettingsFlags>(
                static_cast<uint32_t>(a) &
                static_cast<uint32_t>(b)
        );
}

constexpr SettingsFlags operator~(SettingsFlags a) {
        return static_cast<SettingsFlags>(
                ~static_cast<uint32_t>(a)
        );
}

inline SettingsFlags &operator|=(SettingsFlags &a, const SettingsFlags b) {
        return a = a | b;
}

inline SettingsFlags &operator&=(SettingsFlags &a, const SettingsFlags b) {
        return a = a & b;
}

constexpr bool HasFlag(const SettingsFlags flags, const SettingsFlags flag) {
        return (flags & flag) != SettingsFlags::None;
}

struct SettingsDescriptor {
        std::string s_registryName;
        std::string s_sectionName;
        std::string s_displayName;

        FieldValue s_value;
        std::vector<FieldValue> s_options;

        SettingsFlags s_flags = SettingsFlags::None;
};

struct SettingsChangedEvent : Util::Event {
        const std::string &e_registryName;

        explicit SettingsChangedEvent(const std::string &registryName) : e_registryName(registryName) {}
};

struct PrefixGroupSettingsChangedEvent : Util::Event {
        const std::string &e_registryName;

        explicit PrefixGroupSettingsChangedEvent(const std::string &registryName) : e_registryName(registryName) {}
};

inline Util::EventBus engineBus{};

inline std::vector<SettingsDescriptor> projectRuntimeRegistry{};

namespace ProjectSettings {
        template<typename T>
        std::optional<T> get(const std::string &registryName);

        std::string getPrefix(const std::string &registryName);

        std::vector<SettingsDescriptor *> getByPrefix(const std::string &prefix);

        void set(const std::string &registryName, const SettingsDescriptor &_descriptor);

        void setProjectRoot(const Path &projectRoot);

        void loadProjectSettings(const Path &filepath);
}

struct SettingsRegistrar {
        template<typename T, typename... Options>
        SettingsRegistrar(
                const std::string &registry,
                const std::string &section,
                const std::string &display,
                const SettingsFlags flags,
                T &&defaultValue,
                Options &&... options
        ) {
                ProjectSettings::set(registry, SettingsDescriptor{
                                             .s_registryName = registry,
                                             .s_sectionName = section,
                                             .s_displayName = display,
                                             .s_value = FieldValue{std::forward<T>(defaultValue)},
                                             .s_options = {
                                                     FieldValue{std::forward<Options>(options)}...
                                             },
                                             .s_flags = flags
                                     });
        }
};

#define CONCAT_IMPL(a, b) a##b
#define CONCAT(a, b) CONCAT_IMPL(a, b)

#define PROJECT_SETTINGS(registry, section, display, flags, defaultValue, ...) \
    static SettingsRegistrar CONCAT(settings_, __LINE__)( \
        registry, section, display, flags, defaultValue __VA_OPT__(,) __VA_ARGS__ \
    )

// Registering default settings
//
// prs = project settings

PROJECT_SETTINGS("prs/window.width", "Graphics", "Window Width",
                 SettingsFlags::None, 1920
);

PROJECT_SETTINGS("prs/window.height", "Graphics", "Window Height",
                 SettingsFlags::None, 1080
);

PROJECT_SETTINGS("prs/editor.description", "Editor", "Description",
                 SettingsFlags::Multiline | SettingsFlags::ReadOnly,
                 std::string("Some description")
);

PROJECT_SETTINGS("prs/window.msaa", "Graphics", "MSAA Samples",
                 SettingsFlags::None, 0,
                 0, 1, 2, 4, 8, 16
);

PROJECT_SETTINGS("prs/window.mode", "Graphics", "Window Mode",
                 SettingsFlags::None,
                 "Windowed",
                 "Windowed", "Fullscreen", "Borderless", "Maximized"
);

PROJECT_SETTINGS("runtime/project.path", "System", "Project Path",
                 SettingsFlags::ReadOnly, std::string{}
);
