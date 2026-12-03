#include "resource_directories.hpp"

namespace {
    Util::Directory getEngineFolder(const std::filesystem::path& projectRoot) {
        return Util::Directory(projectRoot).folder(".engine");
    }
}

namespace ResourceDirectories {
    Util::Directory getRawFolder(const std::filesystem::path& projectRoot) {
        return getEngineFolder(projectRoot).folder("raw");
    }

    Util::Directory getTypeFolder(
        const std::filesystem::path& projectRoot,
        const std::string& folderName
    ) {
        return getEngineFolder(projectRoot).folder(folderName);
    }
}
