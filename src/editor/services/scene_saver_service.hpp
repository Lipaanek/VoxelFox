#pragma once

#include <memory>

#include "core/file_system/scene_file_handler.hpp"
#include "core/util/path.hpp"
#include "service.hpp"

class Scene;

class SceneSaverService final : public Service {
private:
        Scene* m_pathScene = nullptr;
        Path m_savedScenePath;

        void saveScene(bool saveAs);
        void openScene();

public:
        explicit SceneSaverService(EditorContext &editorContext);

        void update() override;

        [[nodiscard]] static SceneFile serializeScene(const Scene &scene, const Path &projectRoot);
        [[nodiscard]] static std::unique_ptr<Scene> deserializeScene(const SceneFile &file, const Path &projectRoot);
        [[nodiscard]] static bool isWithinProjectRoot(const Path &projectRoot, const Path &path);
};
