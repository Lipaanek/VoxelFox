#include "import_manager_service.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <format>
#include <system_error>
#include <utility>

#include "core/util/util.hpp"
#include "../editor_context.hpp"

namespace {
        std::string lowercaseExtension(const std::filesystem::path& path) {
                std::string extension = path.extension().string();
                std::ranges::transform(extension,
                                       extension.begin(),
                                       [](const char character) {
                                               return static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
                                       });
                return extension;
        }

        bool matchesFilter(const std::filesystem::path& path, const ImportFileFilter& filter) {
                const std::string extension = lowercaseExtension(path);
                return std::ranges::find(filter.s_extensions, extension) != filter.s_extensions.end();
        }

        struct FormatCandidates {
                const ImportFormatFilter* s_format;
                std::vector<std::filesystem::path> s_sourceFiles;
                std::vector<std::vector<std::filesystem::path>> s_dependencies;
                std::vector<std::filesystem::path> s_otherFiles;
        };

        std::vector<FormatCandidates> collectFormatCandidates(
                const std::vector<std::filesystem::path>& files,
                const std::vector<ImportFormatFilter>& formats
        ) {
                std::vector<FormatCandidates> candidates;
                for (const ImportFormatFilter& format : formats) {
                        FormatCandidates formatCandidates {
                                &format,
                                {},
                                std::vector<std::vector<std::filesystem::path>>(format.s_dependencies.size()),
                                {}
                        };

                        for (const std::filesystem::path& file : files) {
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

        bool isRegularFile(const std::filesystem::path& path) {
                std::error_code error;
                return std::filesystem::is_regular_file(path, error) && !error;
        }

        bool isValidSelection(
                const ImportFileFilter& filter,
                const std::vector<std::filesystem::path>& files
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

        ImportFileGroupViewState makeGroupViewState(
                const ImportFileFilter& filter,
                const std::vector<std::filesystem::path>& files
        ) {
                return {
                        filter.s_label,
                        files,
                        filter.s_required,
                        filter.s_multiple
                };
        }

        void appendSelection(
                std::string& message,
                const ImportFileFilter& filter,
                const std::vector<std::filesystem::path>& files
        ) {
                message += std::format(", {}=", filter.s_label);
                if (files.empty()) {
                        message += "<not provided>";
                        return;
                }

                for (std::size_t i = 0; i < files.size(); ++i) {
                        if (i > 0)
                                message += "; ";
                        message += std::format("'{}'", files[i].string());
                }
        }
}

ImportManagerService::ImportManagerService(EditorContext& editorContext)
        : Service(editorContext),
          m_importFormats {
                  {
                          "Wavefront mesh",
                          {"OBJ", {".obj"}, true, false},
                          {{"MTL override", {".mtl"}, false, false}}
                  },
                  {
                          "Texture",
                          {"Image", {".png", ".jpg", ".jpeg", ".bmp", ".tga"}, true, false},
                          {}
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
        const FormatSelection selection = selectFormat(candidates);
        if (!selection.s_hasSelection || selection.s_ambiguous)
                return;

        const FormatCandidates& selected = candidates[selection.s_index];
        if (!isValidFormatSelection(selected))
                return;

        std::string message = std::format(
                "Import preview (no files copied): format='{}'",
                selected.s_format->s_name
        );
        appendSelection(message, selected.s_format->s_source, selected.s_sourceFiles);
        for (std::size_t i = 0; i < selected.s_format->s_dependencies.size(); ++i)
                appendSelection(
                        message,
                        selected.s_format->s_dependencies[i],
                        selected.s_dependencies[i]
                );

        Util::Log::log(message);

        for (const std::filesystem::path& file : selected.s_otherFiles)
                Util::Log::warning(std::format("Ignoring unsupported import file: {}", file.string()));

        m_droppedFiles.clear();
        publishViewState();
}

void ImportManagerService::publishViewState() const {
        ImportManagerViewState state;
        state.s_stagedFileCount = m_droppedFiles.size();

        const std::vector<FormatCandidates> candidates = collectFormatCandidates(m_droppedFiles, m_importFormats);
        const FormatSelection selection = selectFormat(candidates);
        state.s_ambiguousFormat = selection.s_ambiguous;

        if (selection.s_hasSelection) {
                const FormatCandidates& selected = candidates[selection.s_index];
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
                state.s_canImport = !selection.s_ambiguous && isValidFormatSelection(selected);
                state.s_selection = std::move(formatState);
        }

        m_editorContext.s_eventBus.emit(
                ImportManagerEventNames::StateChanged,
                ImportManagerStateChangedEvent(std::move(state))
        );
}
