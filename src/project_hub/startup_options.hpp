#pragma once

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

enum class StartupMode {
        ProjectHub,
        Editor,
        Playback,
        Export,
};

struct StartupOptions {
        StartupMode mode = StartupMode::ProjectHub;
        std::optional<Path> projectPath;
};

inline StartupOptions parseStartupArguments(const int argc, char *argv[]) {
        StartupOptions options;
        bool modeSpecified = false;

        for (int i = 1; i < argc; ++i) {
                const std::string_view argument = argv[i];
                if (argument == "--editor" || argument == "--playback" || argument == "--export") {
                        if (modeSpecified)
                                throw std::invalid_argument("Specify only one run mode");

                        options.mode = argument == "--editor"
                                               ? StartupMode::Editor
                                               : argument == "--playback"
                                                         ? StartupMode::Playback
                                                         : StartupMode::Export;
                        modeSpecified = true;
                } else if (argument == "--project") {
                        if (options.projectPath || i + 1 >= argc)
                                throw std::invalid_argument("--project requires exactly one path");

                        options.projectPath = Path(argv[++i]);
                } else {
                        throw std::invalid_argument("Unknown argument: " + std::string(argument));
                }
        }

        if (options.mode == StartupMode::Editor && !options.projectPath)
                throw std::invalid_argument("--editor requires --project <project.vfp>");
        if (options.mode == StartupMode::ProjectHub && options.projectPath)
                throw std::invalid_argument("--project requires --editor, --playback, or --export");

        return options;
}
