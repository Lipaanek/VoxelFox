#pragma once

#include <filesystem>
#include <string>

#include "editor/project/project_session.hpp"

class ProjectHubService {
public:
        [[nodiscard]] Path createProject(const Path &parentFolder, const std::string &projectName) const;

        [[nodiscard]] Path validateProjectFile(const Path &projectFile) const;
};
