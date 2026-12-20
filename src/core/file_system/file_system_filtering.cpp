#include "file_system_filtering.hpp"

#include "../util/file_system.hpp"
#include <algorithm>
#include <cctype>

namespace FileFiltering {
        bool hasExtension(const std::filesystem::__cxx11::path &path, const std::string &extension) {
                std::string pathExtension = path.extension().string();
                std::string expectedExtension = extension;
                const auto lowercase = [](const unsigned char character) {
                        return static_cast<char>(std::tolower(character));
                };

                std::ranges::transform(pathExtension, pathExtension.begin(), lowercase);
                std::ranges::transform(expectedExtension, expectedExtension.begin(), lowercase);
                return pathExtension == expectedExtension;
        }

        bool isExcluded(const std::filesystem::__cxx11::path &path) {
                const auto contains = [](const auto &list, const std::string &value) -> bool {
                        return std::ranges::find(list, value) != list.end();
                };

                for (const auto &component: path) {
                        const auto name = component.string();

                        if (contains(filter.s_excludedDirectories, name))
                                return true;
                }

                const auto filename = path.filename().string();

                if (contains(filter.s_excludedFiles, filename))
                        return true;

                for (const auto &extension : filter.s_excludedExtensions) {
                        if (hasExtension(path, extension))
                                return true;
                }

                if (!filter.s_showHiddenFiles && !filename.empty() && filename[0] == '.') {
                        std::error_code error;
                        const bool visibleHiddenDirectory =
                                contains(filter.s_visibleHiddenDirectories, filename)
                                && std::filesystem::is_directory(path, error)
                                && !error;
                        if (!visibleHiddenDirectory)
                                return true;
                }

                return false;
        }
}
