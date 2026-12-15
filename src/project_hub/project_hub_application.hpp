#pragma once

#include "core/scene/environment.hpp"
#include "project_hub_service.hpp"

#include <array>
#include <filesystem>
#include <string>

class ProjectHubApplication final : public Environment {
private:
        UIRenderer m_uiRenderer;
        ProjectHubService m_projectHubService;
        std::array<char, 256> m_projectName{};
        std::array<char, 4096> m_parentFolder{};
        Path m_pendingProjectFile;
        std::string m_error;
        bool m_exitRequested = false;

        void launchEditor(const Path &projectFile);
        void renderContents();

public:
        explicit ProjectHubApplication(const EnvironmentObjects &objects);

        void update(float dt) override;

        void render() override;

        [[nodiscard]] bool shouldExit() const;
};
