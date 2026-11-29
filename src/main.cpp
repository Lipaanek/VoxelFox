#include <memory>
#include <filesystem>
#include <format>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "core/camera/camera.hpp"
#include "core/input/input_system.hpp"
#include "core/project_settings.hpp"
#include "core/renderer/renderer.hpp"
#include "core/scene/environment.hpp"
#include "core/window/window.hpp"
#include "core/scene/scene_manager.hpp"
#include "core/scene/editor.hpp"
#include "core/util/util.hpp"
#include "scene/demo_scene.hpp"

namespace {
    struct CommandLineOptions {
        std::string_view mode = "--editor";
        std::optional<std::filesystem::path> projectPath;
    };

    CommandLineOptions parseArguments(const int argc, char* argv[]) {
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
            }
            else if (argument == "--project") {
                if (options.projectPath.has_value() || i + 1 >= argc) {
                    throw std::invalid_argument("--project requires exactly one project file path");
                }
                options.projectPath = std::filesystem::path(argv[++i]);
            }
            else {
                throw std::invalid_argument(std::format("Unknown argument: {}", argument));
            }
        }

        if (options.projectPath.has_value() && options.mode == "--editor") {
            throw std::invalid_argument("--project can only be used with --playback or --export");
        }

        return options;
    }

    WindowDisplayMode toWindowDisplayMode(const ProjectDisplayMode displayMode) {
        switch (displayMode) {
            case ProjectDisplayMode::Maximized:
                return WindowDisplayMode::Maximized;
            case ProjectDisplayMode::Windowed:
                return WindowDisplayMode::Windowed;
            case ProjectDisplayMode::Fullscreen:
                return WindowDisplayMode::Fullscreen;
        }

        throw std::logic_error("Invalid project display mode");
    }
}

int main(const int argc, char* argv[]) {
    CommandLineOptions options;
    try {
        options = parseArguments(argc, argv);
    }
    catch (const std::exception& error) {
        Util::Log::error(std::format(
            "{}\nUsage: voxelfox.exe [--editor|--playback|--export] [--project <project.vfp>]",
            error.what()
        ));
        return 1;
    }

    std::optional<RuntimeProjectSettings> runtimeSettings;
    if (options.projectPath.has_value()) {
        try {
            runtimeSettings = loadRuntimeProjectSettings(*options.projectPath);
        }
        catch (const std::exception& error) {
            Util::Log::error(std::format("Failed to load runtime project settings: {}", error.what()));
            return 1;
        }
    }

    WindowSettings settings {
        .width = 1920,
        .height = 1080,
        .title = "VoxelFox",
        .vsync = VSync::VSyncEnabled,
        .displayMode = WindowDisplayMode::Maximized,
        .msaaSamples = 2,
    };

    if (runtimeSettings.has_value()) {
        settings.title = runtimeSettings->applicationName.c_str();
        settings.displayMode = toWindowDisplayMode(runtimeSettings->displayMode);
        if (runtimeSettings->displayMode == ProjectDisplayMode::Windowed) {
            settings.width = runtimeSettings->resolutionWidth;
            settings.height = runtimeSettings->resolutionHeight;
        }
        settings.vsync = runtimeSettings->vsyncEnabled
            ? VSync::VSyncEnabled
            : VSync::VSyncDisabled;
        settings.msaaSamples = runtimeSettings->msaaSamples;
    }

    Window window(settings);
    if (runtimeSettings.has_value()) {
        const Vec3 color = runtimeSettings->screenClearColor;
        glClearColor(
            static_cast<GLfloat>(color.x),
            static_cast<GLfloat>(color.y),
            static_cast<GLfloat>(color.z),
            1.0f
        );
    }

    Camera camera;

    Renderer renderer;

    // Setup editor
    SceneManager sceneManager(window, renderer, camera);
    InputSystem input(window);
    std::unique_ptr<Environment> currentEnvironment;

    if (options.mode == "--editor") {
        currentEnvironment = std::make_unique<Editor>(
            sceneManager,
            window,
            input,
            camera
        );
    } else {
        currentEnvironment = std::make_unique<Environment>(EnvironmentObjects {
            .sceneManager = sceneManager,
            .window = window,
            .inputSystem = input,
            .camera = camera,
            .uiRenderMode = UIRenderMode::Runtime
        });
    }

    auto scene = createDemoScene();
    if (!scene)
        return 1;

    currentEnvironment->setScene(std::move(scene));

    double lastTime = glfwGetTime();

    while (!window.shouldClose()) {
        const double currentTime = glfwGetTime();
        const auto dt = static_cast<float>(currentTime - lastTime);
        lastTime = currentTime;

        input.beginInput();
        window.update();

        currentEnvironment->beginUI();

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Render world
        currentEnvironment->update(dt);
        currentEnvironment->render();

        // Display frame
        window.present();
    }

    return 0;
}
