#pragma once

#include <filesystem>
#include <string>

#include "../util/file_system.hpp"

namespace ResourceDirectories {
        Util::Directory getRawFolder(const Path &projectRoot);

        // Automatically creates folder
        Util::Directory getTypeFolder(const Path &projectRoot, const std::string &folderName);

        // Example: copyFile("downloads/model.obj", getTypeFolder("meshes"), true);
        void copyFile(const std::string &from, const std::string &to, bool bOverWrite = false);
}
