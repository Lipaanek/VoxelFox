#pragma once

#include <filesystem>
#include <string>

#include "../util/file_system.hpp"

namespace ResourceDirectories {
    Util::Directory getRawFolder(const std::filesystem::path& projectRoot);

    // Automatically creates folder
    Util::Directory getTypeFolder(
        const std::filesystem::path& projectRoot,
        const std::string& folderName
    );
}
