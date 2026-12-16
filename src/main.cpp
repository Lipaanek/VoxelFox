#include <memory>
#include <filesystem>
#include <format>
#include <stdexcept>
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
#include "project_hub/project_hub_application.hpp"
#include "project_hub/project_hub_service.hpp"
#include "project_hub/startup_options.hpp"
#include "core/resources/resource_directories.hpp"
#include "editor/project/project_session.hpp"
#include "magic_enum/magic_enum.hpp"

namespace {
        bool isEditorMode(const StartupMode mode) {
                return mode == StartupMode::Editor;
        }

        bool isProjectRuntimeMode(const StartupMode mode) {
                return mode == StartupMode::Playback || mode == StartupMode::Export;
        }
}

int main(const int argc, char *argv[]) {
        StartupOptions options;
        try {
                options = parseStartupArguments(argc, argv);
        } catch (const std::exception &error) {
                Util::Log::error(std::format(
                        "{}\n Usage: voxelfox.exe [--editor --project <project.vfp>|--playback [--project <project-root>]|--export [--project <project-root>]]",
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

        if (isEditorMode(options.mode)) {
                try {
                        ProjectHubService projectHubService;
                        options.projectPath = projectHubService.validateProjectFile(*options.projectPath);
                        if (options.projectPath->empty())
                                return 1;

                        const Path projectRoot = options.projectPath->parent_path();
                        ProjectSettings::loadProjectSettings(*options.projectPath);
                        ProjectSettings::setProjectRoot(projectRoot);
                        ResourceDirectories::getRawFolder(projectRoot);
                } catch (const std::exception &error) {
                        Util::Log::error(std::format("Could not initialize editor project: {}", error.what()));
                        return 1;
                }
        }

        if (options.projectPath.has_value()) {
                Util::Log::log(std::format(
                        "{} path: {}",
                        isEditorMode(options.mode) ? "Project file" : "Project root",
                        options.projectPath->string()
                ));
        }

        if (isProjectRuntimeMode(options.mode) && options.projectPath.has_value()) {
                ProjectSettings::loadProjectSettings(*options.projectPath / "project.vfp");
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
        settings.displayMode = magic_enum::enum_cast<WindowDisplayMode>(
                EngineSettings::get<std::string>("eng/window.mode").value()
        ).value();

        if (options.mode == StartupMode::ProjectHub) {
                settings.width = 900;
                settings.height = 620;
                settings.title = "VoxelFox Project Hub";
                settings.displayMode = WindowDisplayMode::Windowed;
        } else if (options.projectPath.has_value()) {
                if (options.mode == StartupMode::Export || options.mode == StartupMode::Playback) {
                        settings.width = ProjectSettings::get<int>("prs/window.width").value_or(settings.width);
                        settings.height = ProjectSettings::get<int>("prs/window.height").value_or(settings.height);
                        settings.msaaSamples = ProjectSettings::get<int>("prs/window.msaa").value_or(settings.msaaSamples);

                        settings.displayMode = magic_enum::enum_cast<WindowDisplayMode>(
                                ProjectSettings::get<std::string>("prs/window.mode").value()
                        ).value();
                }
        }

        Window window(settings);

        Camera camera;

        Renderer renderer;

        // Setup editor
        SceneManager sceneManager(window, renderer, camera);
        InputSystem input(window);
        std::unique_ptr<Environment> currentEnvironment;
        ProjectHubApplication *projectHub = nullptr;

        if (isEditorMode(options.mode)) {
                currentEnvironment = std::make_unique<EditorApplication>(
                        sceneManager,
                        window,
                        input,
                        camera
                );
        } else if (options.mode == StartupMode::ProjectHub) {
                auto hub = std::make_unique<ProjectHubApplication>(EnvironmentObjects{
                        .s_sceneManager = sceneManager,
                        .s_window = window,
                        .s_inputSystem = input,
                        .s_camera = camera,
                });
                projectHub = hub.get();
                currentEnvironment = std::move(hub);
        } else {
                currentEnvironment = std::make_unique<Environment>(EnvironmentObjects{
                        .s_sceneManager = sceneManager,
                        .s_window = window,
                        .s_inputSystem = input,
                        .s_camera = camera,
                });
        }

        if (isProjectRuntimeMode(options.mode)) {
                auto scene = std::make_unique<Scene>();
                if (!scene)
                        return 1;

                currentEnvironment->setScene(std::move(scene));
        }

        double lastTime = glfwGetTime();

        while (!window.shouldClose() && (!projectHub || !projectHub->shouldExit())) {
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
