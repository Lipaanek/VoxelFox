#include "import_manager_service.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <format>
#include <system_error>
#include <utility>

#include "core/project_settings.hpp"
#include "core/resources/resource_directories.hpp"
#include "core/resources/resource_saver.hpp"
#include "core/util/util.hpp"
#include "../editor_context.hpp"
#include "editor/events/scene_events.hpp"

namespace {
        std::string lowercaseExtension(const Path& path) {
                std::string extension = path.extension().string();
                std::ranges::transform(extension,
                                       extension.begin(),
                                       [](const char character) {
                                               return static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
                                       });
                return extension;
        }

        bool matchesFilter(const Path& path, const ImportFileFilter& filter) {
                const std::string extension = lowercaseExtension(path);
                return std::ranges::find(filter.s_extensions, extension) != filter.s_extensions.end();
        }

        struct FormatCandidates {
                const ImportFormatFilter* s_format;
                std::vector<Path> s_sourceFiles;
                std::vector<std::vector<Path>> s_dependencies;
                std::vector<Path> s_otherFiles;
        };

        std::vector<FormatCandidates> collectFormatCandidates(const std::vector<Path>& files, const std::vector<ImportFormatFilter>& formats) {
                std::vector<FormatCandidates> candidates;
                for (const ImportFormatFilter& format : formats) {
                        FormatCandidates formatCandidates {
                                &format,
                                {},
                                std::vector<std::vector<Path>>(format.s_dependencies.size()),
                                {}
                        };

                        for (const Path& file : files) {
                                if (matchesFilter(file, format.s_source)) {
                                        formatCandidates.s_sourceFiles.push_back(file);
                                        continue;
                                }

                                bool isDependency = false;
                                for (std::size_t i = 0; i < format.s_dependencies.size(); ++i) {
                                        if (!matchesFilter(file, format.s_dependencies[i]))
                                                continue;

                                        formatCandidates.s_dependencies[i].push_back(file);
                                        isDependency = true;
                                        break;
                                }

                                if (!isDependency)
                                        formatCandidates.s_otherFiles.push_back(file);
                        }

                        const bool hasDependencies = std::any_of(
                                formatCandidates.s_dependencies.begin(),
                                formatCandidates.s_dependencies.end(),
                                [](const auto& dependencyFiles) {
                                        return !dependencyFiles.empty();
                                }
                        );
                        if (!formatCandidates.s_sourceFiles.empty() || hasDependencies)
                                candidates.push_back(std::move(formatCandidates));
                }

                return candidates;
        }

        struct FormatSelection {
                std::size_t s_index = 0;
                bool s_hasSelection = false;
                bool s_ambiguous = false;
        };

        FormatSelection selectFormat(const std::vector<FormatCandidates>& candidates) {
                FormatSelection selection;
                std::size_t formatsWithSources = 0;
                for (std::size_t i = 0; i < candidates.size(); ++i) {
                        if (candidates[i].s_sourceFiles.empty())
                                continue;

                        ++formatsWithSources;
                        selection.s_index = i;
                }

                selection.s_ambiguous = formatsWithSources > 1;
                selection.s_hasSelection = formatsWithSources == 1;
                if (formatsWithSources == 0 && candidates.size() == 1) {
                        selection.s_index = 0;
                        selection.s_hasSelection = true;
                }

                return selection;
        }

        bool isRegularFile(const Path& path) {
                std::error_code error;
                return std::filesystem::is_regular_file(path, error) && !error;
        }

        bool isValidSelection(
                const ImportFileFilter& filter,
                const std::vector<Path>& files
        ) {
                if ((filter.s_required && files.empty()) || (!filter.s_multiple && files.size() > 1))
                        return false;

                return std::ranges::all_of(files, isRegularFile);
        }

        bool isValidFormatSelection(const FormatCandidates& candidate) {
                if (!isValidSelection(candidate.s_format->s_source, candidate.s_sourceFiles))
                        return false;

                for (std::size_t i = 0; i < candidate.s_format->s_dependencies.size(); ++i) {
                        if (!isValidSelection(candidate.s_format->s_dependencies[i], candidate.s_dependencies[i]))
                                return false;
                }

                return true;
        }

        ImportFileGroupViewState makeGroupViewState(const ImportFileFilter& filter, const std::vector<Path>& files) {
                return {
                        .s_label = filter.s_label,
                        .s_files = files,
                        .s_required = filter.s_required,
                        .s_multiple = filter.s_multiple
                };
        }

        struct MeshImportPaths {
                Path s_objectFile;
                Path s_materialFile;
                Path s_resourceFile;
        };

        MeshImportPaths findAvailableMeshPaths(const Path& sourceFile, const Path& sourceMaterialFile, const Path& projectRoot) {
                const Path meshFolder = ResourceDirectories::getTypeFolder(projectRoot, "meshes").path();
                const Path rawFolder = ResourceDirectories::getRawFolder(projectRoot).path();
                const std::string baseName = sourceFile.stem().string();
                for (std::size_t suffix = 1; ; ++suffix) {
                        const std::string stem = suffix == 1 ? baseName : std::format("{}_{}", baseName, suffix);

                        const Path objectFile = meshFolder / (stem + sourceFile.extension().string());
                        const Path resourceFile = rawFolder / (stem + ".mesh");
                        const Path materialFile = meshFolder / (stem + sourceMaterialFile.extension().string());

                        if (!std::filesystem::exists(objectFile)
                            && !std::filesystem::exists(resourceFile)
                            && (sourceMaterialFile.empty() || !std::filesystem::exists(materialFile))) {
                                return {
                                        .s_objectFile = objectFile,
                                        .s_materialFile = sourceMaterialFile.empty() ? Path{} : materialFile,
                                        .s_resourceFile = resourceFile
                                };
                        }
                }
        }

        void cleanupIncompleteImport(const std::vector<Path>& files) {
                for (const Path& file : files) {
                        std::error_code cleanupError;
                        std::filesystem::remove(file, cleanupError);
                        if (cleanupError) {
                                Util::Log::warning(std::format(
                                        "Could not remove incomplete import file '{}': {}",
                                        file.string(),
                                        cleanupError.message()
                                ));
                        }
                }
        }
}

ImportManagerService::ImportManagerService(EditorContext& editorContext)
        : Service(editorContext),
          m_importFormats {
                  {
                          .s_name = "Wavefront mesh",
                          .s_source = {.s_label = "OBJ", .s_extensions = {".obj"}, .s_required = true, .s_multiple = false},
                          .s_dependencies = {{.s_label = "MTL override", .s_extensions = {".mtl"}, .s_required = false, .s_multiple = false} }
                  }
          } {

        m_editorContext.s_eventBus.subscribe<ImportFilesAcceptedEvent>(
                ImportManagerEventNames::FilesAccepted,
                [this](const ImportFilesAcceptedEvent& event) {
                        m_droppedFiles.insert(m_droppedFiles.end(), event.s_files.begin(), event.s_files.end());
                        publishViewState();
                },
                this
        );
        m_editorContext.s_eventBus.subscribe<ImportClearRequestedEvent>(
                ImportManagerEventNames::ClearRequested,
                [this](const ImportClearRequestedEvent&) {
                        clearSelection();
                },
                this
        );
        m_editorContext.s_eventBus.subscribe<ImportRequestedEvent>(
                ImportManagerEventNames::ImportRequested,
                [this](const ImportRequestedEvent&) {
                        importSelection();
                },
                this
        );


        publishViewState();
}

ImportManagerService::~ImportManagerService() {
        m_editorContext.s_eventBus.unsubscribeOwner(this);
}

void ImportManagerService::clearSelection() {
        m_droppedFiles.clear();
        publishViewState();
}

void ImportManagerService::importSelection() {
        const std::vector<FormatCandidates> candidates = collectFormatCandidates(m_droppedFiles, m_importFormats);
        const auto [s_index, s_hasSelection, s_ambiguous] = selectFormat(candidates);
        if (!s_hasSelection || s_ambiguous)
                return;

        const FormatCandidates& selected = candidates[s_index];
        if (!isValidFormatSelection(selected))
                return;

        const auto projectRoot = ProjectSettings::get<std::string>("runtime/project.path");
        if (!projectRoot || projectRoot->empty()) {
                Util::Log::error("Cannot import mesh without an active project");
                return;
        }

        std::vector<Path> createdFiles;
        Path resourceFile;
        bool imported = false;
        
        try {
                const Path sourceObjectFile = selected.s_sourceFiles.front();
                const Path sourceMaterialFile = selected.s_dependencies.empty()
                        || selected.s_dependencies.front().empty()
                        ? Path{}
                        : selected.s_dependencies.front().front();
                        
                const Path projectPath(*projectRoot);
                const MeshImportPaths importPaths = findAvailableMeshPaths(
                        sourceObjectFile,
                        sourceMaterialFile,
                        projectPath
                );

                createdFiles.push_back(importPaths.s_objectFile);
                std::filesystem::copy_file(sourceObjectFile, importPaths.s_objectFile);

                if (!sourceMaterialFile.empty()) {
                        createdFiles.push_back(importPaths.s_materialFile);
                        std::filesystem::copy_file(sourceMaterialFile, importPaths.s_materialFile);
                }

                resourceFile = importPaths.s_resourceFile;
                createdFiles.push_back(resourceFile);
                ResourceSaver::saveMesh(importPaths.s_objectFile, importPaths.s_materialFile);

                std::error_code resourceStatusError;
                imported = std::filesystem::is_regular_file(resourceFile, resourceStatusError);
                if (!imported) {
                        if (resourceStatusError) {
                                Util::Log::error(std::format(
                                        "Could not verify mesh resource '{}': {}",
                                        resourceFile.string(),
                                        resourceStatusError.message()
                                ));
                        } else {
                                Util::Log::error("Mesh resource file was not created");
                        }
                }
        } catch (const std::exception& error) {
                Util::Log::error(std::format("Could not import mesh: {}", error.what()));
        }

        if (!imported) {
                cleanupIncompleteImport(createdFiles);
                return;
        }

        Util::Log::log(std::format("Imported mesh resource: {}", resourceFile.string()));
        for (const Path& file : selected.s_otherFiles)
                Util::Log::warning(std::format("Ignoring unsupported import file: {}", file.string()));

        m_droppedFiles.clear();
        publishViewState();
}

void ImportManagerService::publishViewState() const {
        ImportManagerViewState state;
        state.s_stagedFileCount = m_droppedFiles.size();

        const std::vector<FormatCandidates> candidates = collectFormatCandidates(m_droppedFiles, m_importFormats);
        const auto [s_index, s_hasSelection, s_ambiguous] = selectFormat(candidates);
        state.s_ambiguousFormat = s_ambiguous;

        if (s_hasSelection) {
                const FormatCandidates& selected = candidates[s_index];
                ImportFormatViewState formatState;
                formatState.s_name = selected.s_format->s_name;
                formatState.s_source = makeGroupViewState(selected.s_format->s_source, selected.s_sourceFiles);
                formatState.s_ignoredFileCount = selected.s_otherFiles.size();
                formatState.s_dependencies.reserve(selected.s_format->s_dependencies.size());
                for (std::size_t i = 0; i < selected.s_format->s_dependencies.size(); ++i) {
                        formatState.s_dependencies.push_back(
                                makeGroupViewState(
                                        selected.s_format->s_dependencies[i],
                                        selected.s_dependencies[i]
                                )
                        );
                }
                state.s_canImport = !s_ambiguous && isValidFormatSelection(selected);
                state.s_selection = std::move(formatState);
        }

        m_editorContext.s_eventBus.emit(
                ImportManagerEventNames::StateChanged,
                ImportManagerStateChangedEvent(std::move(state))
        );
}
