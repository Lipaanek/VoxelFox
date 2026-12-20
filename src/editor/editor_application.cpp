#include "editor_application.hpp"

#include <memory>

#include "core/input/input_system.hpp"
#include "core/resources/resource_types/mesh_resource.hpp"
#include "core/scene/scene.hpp"
#include "core/util/util.hpp"
#include "nodes/mesh_instance_3d.hpp"
#include "nodes/node3d.hpp"
#include "panels/files_panel.hpp"
#include "panels/properties_panel.hpp"
#include "panels/scene_panel.hpp"
#include "services/key_shortcuts.hpp"
#include "services/import_manager_service.hpp"
#include "services/scene_saver_service.hpp"

EditorApplication::EditorApplication(
        SceneManager &sceneManager,
        Window &window,
        InputSystem &inputSystem,
        Camera &camera
)
        : Environment({
                  .s_sceneManager = sceneManager,
                  .s_window = window,
                  .s_inputSystem = inputSystem,
                  .s_camera = camera,
                  .s_inputMapScope = InputMapScope::Editor
          }),
          m_uiRenderer(window),
          m_editorContext(sceneManager, window, inputSystem, camera, m_eventBus),
          m_editorCommandDispatcher(m_editorContext),
          m_importManagerWindow(m_editorContext),
          m_menuBar(m_editorContext),
          m_dockLayout(m_editorContext) {

        inputSystem.setEditorDefaultBindings();

        m_panels.emplace_back(std::make_unique<ScenePanel>(m_editorContext));
        m_panels.emplace_back(std::make_unique<FilesPanel>(m_editorContext));
        m_panels.emplace_back(std::make_unique<PropertiesPanel>(m_editorContext));

        m_editorScripts.emplace_back(std::make_unique<LuaScript>(m_luaEngine));

        auto& script = *m_editorScripts.back();
        const auto scriptResult = script.setScript(
                "assets/scripts/camera_inputs.lua",
                {"editor"}
        );

        Util::Log::scriptLoadLog(scriptResult);

        m_luaEngine.addScript(&script);
        m_luaEngine.runReady();

        m_services.emplace_back(std::make_unique<KeyShortcuts>(m_editorContext));
        m_services.emplace_back(std::make_unique<ImportManagerService>(m_editorContext));
        m_services.emplace_back(std::make_unique<SceneSaverService>(m_editorContext));

        for (const auto& service : m_services) {
                service->start();
        }

        auto scene = std::make_unique<Scene>();
        auto root = std::make_unique<Node3D>("Root");

        // const MeshAssetRefs assetRefs{
        //         .objectFile = R"(C:\Users\lipov\Downloads\Studanka2\Studanka2.obj)",
        //         .materialFile = ""
        // };
        //
        // if (assetRefs.objectFile.empty()) {
        //         Util::Log::error("Set the editor test mesh OBJ path before loading a mesh");
        // } else {
        //         const auto meshResource = scene->getResourceManager().create<MeshResource>(
        //                 [&assetRefs](MeshResource &resource) {
        //                         return resource.loadFromFiles(assetRefs);
        //                 }
        //         );
        //
        //         if (meshResource) {
        //                 auto mesh = std::make_unique<MeshInstance3D>("Test Mesh");
        //                 mesh->setMesh(meshResource->getID());
        //                 root->addChild(std::move(mesh));
        //         }
        // }

        scene->setRoot(std::move(root));
        setScene(std::move(scene));
}

void EditorApplication::update(const float dt) {
        Environment::update(dt);
        m_luaEngine.runUpdate(dt);
        m_editorCommandDispatcher.processCommands();
}

void EditorApplication::render() {
        Environment::render();

        const auto [beforeMouse, beforeKeyboard] = m_uiRenderer.begin();
        m_inputSystem.setUICapture(beforeMouse, beforeKeyboard);

        m_menuBar.render();

        m_dockLayout.render();
        for (const auto &panel: m_panels)
                panel->render();
        m_importManagerWindow.render(m_editorContext.s_windowStates.s_showImportManager);

        const auto [afterMouse, afterKeyboard] = m_uiRenderer.end();
        m_inputSystem.setUICapture(afterMouse, afterKeyboard);

        for (const auto& service : m_services) {
                service->update();
        }

        // Simple log
        // TODO: Saving
        if (m_editorContext.s_windowStates.s_saveProject) {
                Util::Log::log("Saving project...");

                m_editorContext.s_windowStates.s_saveProject = false;
        }
}
