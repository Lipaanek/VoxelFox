#pragma once

#include <filesystem>
#include <utility>
#include "../../core/file_system/project_file_handler.hpp"

using Path = std::filesystem::path;

struct ProjectSession {
        Path s_activeProjectFilePath;
        Path s_activeProjectRoot;

        ProjectFileHandler s_projectFileHandler;

        ProjectSession(Path projectRoot, Path projectFile)
                : s_activeProjectFilePath(std::move(projectFile)), s_activeProjectRoot(std::move(projectRoot)),
                  s_projectFileHandler(ProjectFile{.file = Util::File{projectFile}}) {
        }
};
