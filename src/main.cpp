#include <memory>
#include <filesystem>
#include <format>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "core/engine_settings.hpp"
#include "core/camera/camera.hpp"
#include "core/input/input_system.hpp"
#include "core/renderer/renderer.hpp"
#include "core/scene/environment.hpp"
#include "core/window/window.hpp"
#include "core/scene/scene_manager.hpp"
#include "core/util/util.hpp"
#include "editor/editor_application.hpp"

namespace {
        struct CommandLineOptions {
                std::string_view mode = "--editor";
                std::optional<std::filesystem::path> projectPath;
        };

        CommandLineOptions parseArguments(const int argc, char *argv[]) {
                CommandLineOptions options;
                bool modeSpecified = false;
                for (int i = 1; i < argc; ++i) {
                        const std::string_view argument = argv[i];
                        if (argument == "--editor" || argument == "--playback" || argument == "--export") {
                                if (modeSpecified) {
                                        throw std::invalid_argument("Specify only one run mode");
                                }
                                options.mode = argument;
                                modeSpecified = true;
                        } else if (argument == "--project") {
                                if (options.projectPath.has_value() || i + 1 >= argc) {
                                        throw std::invalid_argument("--project requires exactly one project root path");
                                }
                                options.projectPath = std::filesystem::path(argv[++i]);
                        } else {
                                throw std::invalid_argument(std::format("Unknown argument: {}", argument));
                        }
                }

                if (options.projectPath.has_value() && options.mode == "--editor") {
                        throw std::invalid_argument("--project can only be used with --playback or --export");
                }

                return options;
        }
}

int main(const int argc, char *argv[]) {
        CommandLineOptions options;
        try {
                options = parseArguments(argc, argv);
        } catch (const std::exception &error) {
                Util::Log::error(std::format(
                        "{}\n Usage: voxelfox.exe [--editor|--playback|--export] [--project <project-root>]",
                        error.what()
                ));
                return 1;
        }

        // To make sure the dir exists
        Util::Directory dir{Util::getAPPDATADir()};
        if (!std::filesystem::exists(Util::getAPPDATADir() / "editor.cfg")) {
                Util::File f = dir.file("editor.cfg");
                f.writeText("# VoxelFox engine settings");
        }

        EngineSettings::loadEngineSettings(Util::getAPPDATADir() / "editor.cfg");

        if (options.projectPath.has_value()) {
                Util::Log::log(std::format("Project root path: {}", options.projectPath.value().string()));
        }

        if (options.mode != "--editor" && options.projectPath.has_value()) {
                ProjectSettings::loadProjectSettings(options.projectPath.value() / "project.vfp");
        }

        // Default editor settings
        WindowSettings settings{
                .width = 1920,
                .height = 1080,
                .title = "VoxelFox",
                .vsync = VSync::VSyncEnabled,
                .displayMode = WindowDisplayMode::Maximized,
                .msaaSamples = 0,
        };

        settings.msaaSamples = EngineSettings::get<int>("eng/window.msaa").value_or(settings.msaaSamples);

        if (options.mode != "--editor" && options.projectPath.has_value()) {
                settings.width = ProjectSettings::get<int>("prs/window.width").value_or(settings.width);
                settings.height = ProjectSettings::get<int>("prs/window.height").value_or(settings.height);
                settings.msaaSamples = ProjectSettings::get<int>("prs/window.msaa").value_or(settings.msaaSamples);

                const auto windowMode = ProjectSettings::get<std::string>("prs/window.mode");
                if (windowMode == "Windowed") {
                        settings.displayMode = WindowDisplayMode::Windowed;
                } else if (windowMode == "Fullscreen") {
                        settings.displayMode = WindowDisplayMode::Fullscreen;
                } else if (windowMode == "Borderless") {
                        settings.displayMode = WindowDisplayMode::Borderless;
                }
        }

        Window window(settings);

        Camera camera;

        Renderer renderer;

        // Setup editor
        SceneManager sceneManager(window, renderer, camera);
        InputSystem input(window);
        std::unique_ptr<Environment> currentEnvironment;

        if (options.mode == "--editor") {
                currentEnvironment = std::make_unique<EditorApplication>(
                        sceneManager,
                        window,
                        input,
                        camera
                );
        } else {
                currentEnvironment = std::make_unique<Environment>(EnvironmentObjects{
                        .s_sceneManager = sceneManager,
                        .s_window = window,
                        .s_inputSystem = input,
                        .s_camera = camera,
                });
        }

        if (options.mode != "--editor") {
                auto scene = std::make_unique<Scene>();
                if (!scene)
                        return 1;

                currentEnvironment->setScene(std::move(scene));
        }

        double lastTime = glfwGetTime();

        while (!window.shouldClose()) {
                const double currentTime = glfwGetTime();
                const auto dt = static_cast<float>(currentTime - lastTime);
                lastTime = currentTime;

                input.beginInput();
                window.update();

                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

                // Render world
                currentEnvironment->update(dt);
                currentEnvironment->render();

                // Display frame
                window.present();
        }

        return 0;
}
