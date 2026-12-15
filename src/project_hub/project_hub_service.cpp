#include "project_hub_service.hpp"

#include "core/file_system/project_file_handler.hpp"
#include "core/project_settings.hpp"
#include "core/resources/resource_directories.hpp"
#include "core/util/path.hpp"
#include "core/util/util.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string>

namespace {
        bool validateProjectName(const Path &parentFolder, const std::string &projectName) {
                const Path namePath(projectName);
                if (parentFolder.empty() || !std::filesystem::is_directory(parentFolder)) {
                        Util::Log::error("Choose an existing parent folder");
                        return false;
                }

                if (projectName.find_first_not_of(" \t\r\n") == std::string::npos ||
                    namePath == "." ||
                    namePath == ".." ||
                    namePath.has_parent_path() ||
                    namePath.has_root_name() ||
                    namePath.has_root_directory()) {
                        Util::Log::error("Enter a project name without path separators");
                        return false;
                }

                if (std::filesystem::exists(parentFolder / namePath)) {
                        Util::Log::error("A folder with that project name already exists");
                        return false;
                }

                return true;
        }

        ProjectFileEnvironment getDefaultProjectEnvironment() {
                ProjectFileEnvironment environment;
                for (const SettingsDescriptor *setting: ProjectSettings::getByPrefix("prs/")) {
                        environment[setting->s_sectionName].insert_or_assign(
                                setting->s_displayName,
                                setting->s_value
                        );
                }
                return environment;
        }
}

Path ProjectHubService::createProject(const Path &parentFolder, const std::string &projectName) const {
        if (!validateProjectName(parentFolder, projectName))
                return {};

        const Path projectRoot = std::filesystem::absolute(parentFolder / projectName).lexically_normal();
        if (!std::filesystem::create_directory(projectRoot)) {
                Util::Log::error("Could not create the project folder");

                return "";
        }

        ResourceDirectories::getRawFolder(projectRoot);

        const Path projectFile = projectRoot / "project.vfp";
        const ProjectFileHandler handler{
                ProjectFile{
                        .file = Util::File(projectFile),
                        .environment = getDefaultProjectEnvironment()
                }
        };
        handler.save();
        return projectFile;
}

Path ProjectHubService::validateProjectFile(const Path &projectFile) const {
        const Path absolutePath = std::filesystem::absolute(projectFile).lexically_normal();
        if (!std::filesystem::is_regular_file(absolutePath)) {
                Util::Log::error("Select an existing VoxelFox project file");

                return "";
        }

        std::string extension = absolutePath.extension().string();
        std::ranges::transform(extension
                               ,
                               extension.begin(),
                               [](const unsigned char character) {
                                       return static_cast<char>(std::tolower(character));
                               }
        );
        if (extension != ".vfp") {
                Util::Log::error("Project files must use the .vfp extension");

                return "";
        }

        const ProjectFileHandler handler { ProjectFile { .file = Util::File(absolutePath) } };
        handler.load();

        return absolutePath;
}
