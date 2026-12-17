#include "scene_manager.hpp"

SceneManager::SceneManager(Window &window, Renderer &renderer, Camera &camera)
        : m_window(window), m_renderer(renderer), m_camera(camera) {
}

void SceneManager::setScene(std::unique_ptr<Scene> scene) {
        m_currentScene = std::move(scene);
        m_firstSceneRun = true;
        m_warnedMissingRoot = false;
}

Scene *SceneManager::getCurrentScene() const {
        return m_currentScene.get();
}

void SceneManager::update(const float dt) {
        if (m_currentScene == nullptr) return;

        if (m_firstSceneRun == true) {
                m_firstSceneRun = false;
                m_currentScene->ready();
        }

        m_currentScene->update(dt);
}

void SceneManager::render() {
        if (this->m_currentScene) {
                if (this->m_currentScene->getRoot() == nullptr) {
                        if (!m_warnedMissingRoot) {
                                Util::Log::warning("Tried rendering scene with no root");
                                m_warnedMissingRoot = true;
                        }

                        return;
                }

                m_warnedMissingRoot = false;

                const FrameRenderData data = m_collector.collect(*m_currentScene, m_window, m_camera);
                m_renderer.render(data, *this->m_currentScene);
        }
}
