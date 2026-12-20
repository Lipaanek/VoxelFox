#pragma once
#include <filesystem>
#include <string>
#include <vector>

#include "editor/project/project_session.hpp"

struct FileSystemFilter {
        std::vector<std::string> s_excludedDirectories{};
        std::vector<std::string> s_excludedFiles{};
        std::vector<std::string> s_excludedExtensions{};
        std::vector<std::string> s_visibleHiddenDirectories{};
        bool s_showHiddenFiles = false;
};

inline auto filter = FileSystemFilter{
        .s_excludedDirectories = {
                ".git",
                ".vs",
                "build",
                "bin",
                "obj",
                "meshes",
        },

        .s_excludedFiles = {
                ".DS_Store",
                "Thumbs.db",
        },

        .s_excludedExtensions = {
                ".o",
                ".obj",
                ".dll",
                ".exe",
                ".pdb",
                ".vfp",
        },

        .s_visibleHiddenDirectories = {
                ".engine",
        },

        .s_showHiddenFiles = false,
};

namespace FileFiltering {
        bool hasExtension(const Path &path, const std::string &extension);
        bool isExcluded(const Path &path);
}