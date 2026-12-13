#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace std::filesystem::__cxx11 {
        class path;
}

struct FileSystemFilter {
        std::vector<std::string> s_excludedDirectories{};
        std::vector<std::string> s_excludedFiles{};
        std::vector<std::string> s_excludedExtensions{};
        bool s_showHiddenFiles = false;
};

inline auto filter = FileSystemFilter{
        .s_excludedDirectories = {
                ".git",
                ".vs",
                "build",
                "bin",
                "obj",
                ".engine",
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

        .s_showHiddenFiles = false,
};

namespace FileFiltering {
        bool isExcluded(const std::filesystem::__cxx11::path &path);
}