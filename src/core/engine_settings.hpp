#pragma once

#include "project_settings.hpp"
#include "file_system/project_file_handler.hpp"

inline std::vector<SettingsDescriptor> engineRuntimeRegistry{};

inline ProjectFileHandler engineFileHandler{ProjectFile{.file = Util::File("engine.cfg")}};

namespace EngineSettings {
        template<typename T>
        std::optional<T> get(const std::string &registryName);

        std::string getPrefix(const std::string &registryName);

        std::vector<SettingsDescriptor *> getByPrefix(const std::string &prefix);

        void set(const std::string &registryName, const SettingsDescriptor &_descriptor);

        void loadEngineSettings(const Path &filePath);
}

#define CONCAT_IMPL(a, b) a##b
#define CONCAT(a, b) CONCAT_IMPL(a, b)

#define ENGINE_SETTINGS(registry, section, display, flags, defaultValue, ...) \
    static SettingsRegistrar CONCAT(settings_, __LINE__)( \
        registry, section, display, flags, defaultValue __VA_OPT__(,) __VA_ARGS__ \
    )

ENGINE_SETTINGS(
        "eng/window.msaa",
        "Graphics",
        "MSAA Samples",
        SettingsFlags::None,
        4,
        0, 1, 2, 4, 8, 16
);

ENGINE_SETTINGS(
        "eng/window.vsync",
        "Graphics",
        "V-Sync",
        SettingsFlags::None,
        true
);

ENGINE_SETTINGS(
        "eng/window.mode",
        "Graphics",
        "Display Mode",
        SettingsFlags::None,
        "Maximized",
        "Windowed", "Fullscreen", "Maximized"
);