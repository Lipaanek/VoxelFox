#include "import_manager_window.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <format>
#include <string>
#include <system_error>
#include <utility>

#include "core/util/util.hpp"

namespace {
        std::string lowercaseExtension(const std::filesystem::path& path) {
                std::string extension = path.extension().string();
                std::ranges::transform(extension
                                       ,
                                       extension.begin(),
                                       [](const char character) {
                                               return static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
                                       }
                );
                return extension;
        }

        bool matchesFilter(const std::filesystem::path& path, const ImportFileFilter& filter) {
                const std::string extension = lowercaseExtension(path);
                return std::ranges::find(filter.s_extensions, extension)
                       != filter.s_extensions.end();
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
}

ImportManagerWindow::ImportManagerWindow()
        : GuiWindow("Import Manager", ImGuiWindowFlags_NoDocking),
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
        i_engineEventBus.subscribe<FilesDroppedEvent>("engine.input.files_dropped", [this](const FilesDroppedEvent& event) {
                m_pendingDrops.push_back(PendingDrop { event.s_x, event.s_y, event.s_files });
        }, this);
}

ImportManagerWindow::~ImportManagerWindow() {
        i_engineEventBus.unsubscribeOwner(this);
}

void ImportManagerWindow::render(bool& isOpen) {
        if (!isOpen) {
                m_pendingDrops.clear();
                return;
        }

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(
                ImVec2(
                        viewport->WorkPos.x + viewport->WorkSize.x * 0.56f,
                        viewport->WorkPos.y + viewport->WorkSize.y * 0.08f
                ),
                ImGuiCond_FirstUseEver
        );
        ImGui::SetNextWindowSize(ImVec2(420.0f, 340.0f), ImGuiCond_FirstUseEver);
        GuiWindow::render(isOpen);
}

void ImportManagerWindow::renderWindow() {
        ImGui::TextDisabled("Drop a supported source file and its declared dependencies.");

        const float dropTargetWidth = ImGui::GetContentRegionAvail().x;
        const ImVec2 dropTargetSize(dropTargetWidth, 112.0f);
        ImGui::InvisibleButton("##file_drop_target", dropTargetSize);

        const bool hovered = ImGui::IsItemHovered();
        const ImVec2 targetMin = ImGui::GetItemRectMin();
        const ImVec2 targetMax = ImGui::GetItemRectMax();
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(
                targetMin,
                targetMax,
                ImGui::GetColorU32(hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg),
                8.0f
        );
        drawList->AddRect(
                targetMin,
                targetMax,
                ImGui::GetColorU32(hovered ? ImGuiCol_CheckMark : ImGuiCol_Border),
                8.0f
        );

        constexpr auto title = "Drop files here";
        constexpr auto subtitle = "Their paths will appear below";
        const ImVec2 titleSize = ImGui::CalcTextSize(title);
        const ImVec2 subtitleSize = ImGui::CalcTextSize(subtitle);
        const float centerY = targetMin.y + dropTargetSize.y * 0.5f;
        drawList->AddText(
                ImVec2(targetMin.x + (dropTargetSize.x - titleSize.x) * 0.5f, centerY - titleSize.y),
                ImGui::GetColorU32(ImGuiCol_Text),
                title
        );
        drawList->AddText(
                ImVec2(targetMin.x + (dropTargetSize.x - subtitleSize.x) * 0.5f, centerY + 2.0f),
                ImGui::GetColorU32(ImGuiCol_TextDisabled),
                subtitle
        );

        const ImVec2 viewportPos = ImGui::GetMainViewport()->Pos;
        for (const PendingDrop& drop : m_pendingDrops) {
                const ImVec2 dropPosition(
                        viewportPos.x + static_cast<float>(drop.x),
                        viewportPos.y + static_cast<float>(drop.y)
                );
                if (dropPosition.x < targetMin.x || dropPosition.x > targetMax.x
                    || dropPosition.y < targetMin.y || dropPosition.y > targetMax.y)
                        continue;

                m_droppedFiles.insert(m_droppedFiles.end(), drop.files.begin(), drop.files.end());
        }
        m_pendingDrops.clear();

        ImGui::Separator();
        const std::vector<FormatCandidates> candidates = collectFormatCandidates(m_droppedFiles, m_importFormats);
        const FormatCandidates* selectedFormat = nullptr;
        std::size_t formatsWithSources = 0;
        for (const FormatCandidates& candidate : candidates) {
                if (candidate.s_sourceFiles.empty())
                        continue;

                ++formatsWithSources;
                selectedFormat = &candidate;
        }
        const bool ambiguousFormat = formatsWithSources > 1;
        if (formatsWithSources == 0 && candidates.size() == 1)
                selectedFormat = &candidates.front();

        if (m_droppedFiles.empty()) {
                ImGui::TextDisabled("No files staged.");
        } else {
                ImGui::Text("Staged source files");
                ImGui::SameLine();
                if (ImGui::SmallButton("Clear")) {
                        m_droppedFiles.clear();
                        return;
                }

                if (ambiguousFormat) {
                        ImGui::TextColored(
                                ImVec4(1.0f, 0.65f, 0.25f, 1.0f),
                                "Files from multiple resource types are staged. Import one type at a time."
                        );
                } else if (!selectedFormat) {
                        ImGui::TextDisabled(
                                "No supported resource files detected (%zu staged).",
                                m_droppedFiles.size()
                        );
                } else {
                        const ImportFormatFilter& format = *selectedFormat->s_format;
                        const ImportFileFilter& sourceFilter = format.s_source;
                        ImGui::Text("Resource type: %s", format.s_name.c_str());

                        if (selectedFormat->s_sourceFiles.size() == 1) {
                                ImGui::TextWrapped(
                                        "%s: %s",
                                        sourceFilter.s_label.c_str(),
                                        selectedFormat->s_sourceFiles.front().string().c_str()
                                );
                        } else if (selectedFormat->s_sourceFiles.empty()) {
                                ImGui::TextDisabled(
                                        "%s: %s",
                                        sourceFilter.s_label.c_str(),
                                        sourceFilter.s_required ? "required" : "not provided"
                                );
                        } else {
                                ImGui::TextColored(
                                        ImVec4(1.0f, 0.65f, 0.25f, 1.0f),
                                        "%s: %zu files",
                                        sourceFilter.s_label.c_str(),
                                        selectedFormat->s_sourceFiles.size()
                                );
                                for (const std::filesystem::path& file : selectedFormat->s_sourceFiles)
                                        ImGui::TextWrapped("%s", file.string().c_str());
                        }

                        for (std::size_t i = 0; i < format.s_dependencies.size(); ++i) {
                                const ImportFileFilter& filter = format.s_dependencies[i];
                                const std::vector<std::filesystem::path>& files = selectedFormat->s_dependencies[i];
                                if (files.size() == 1) {
                                        ImGui::TextWrapped(
                                                "%s: %s",
                                                filter.s_label.c_str(),
                                                files.front().string().c_str()
                                        );
                                } else if (files.empty()) {
                                        ImGui::TextDisabled(
                                                "%s: %s",
                                                filter.s_label.c_str(),
                                                filter.s_required ? "required" : "optional"
                                        );
                                } else if (!filter.s_multiple) {
                                        ImGui::TextColored(
                                                ImVec4(1.0f, 0.65f, 0.25f, 1.0f),
                                                "%s: only one file is supported (%zu found)",
                                                filter.s_label.c_str(),
                                                files.size()
                                        );
                                } else {
                                        ImGui::Text("%s: %zu files", filter.s_label.c_str(), files.size());
                                        for (const std::filesystem::path& file : files)
                                                ImGui::TextWrapped("%s", file.string().c_str());
                                }
                        }

                        if (!selectedFormat->s_otherFiles.empty()) {
                                ImGui::TextDisabled(
                                        "%zu file(s) are not used by this resource and will be ignored.",
                                        selectedFormat->s_otherFiles.size()
                                );
                        }
                }
        }

        bool canImport = selectedFormat != nullptr && !ambiguousFormat && isValidSelection(selectedFormat->s_format->s_source, selectedFormat->s_sourceFiles);
        if (selectedFormat && !ambiguousFormat) {
                for (std::size_t i = 0; i < selectedFormat->s_format->s_dependencies.size(); ++i) {
                        const ImportFileFilter& filter = selectedFormat->s_format->s_dependencies[i];
                        const std::vector<std::filesystem::path>& files = selectedFormat->s_dependencies[i];
                        if (!isValidSelection(filter, files))
                                canImport = false;
                }
        }

        ImGui::Separator();
        ImGui::BeginDisabled(!canImport);
        const bool importRequested = ImGui::Button("Import", ImVec2(-1.0f, 0.0f));
        ImGui::EndDisabled();

        if (importRequested && selectedFormat && canImport) {
                auto message = std::format(
                        "Import preview (no files copied): format='{}'",
                        selectedFormat->s_format->s_name
                );
                const auto appendSelection = [&message](const ImportFileFilter& filter, const std::vector<std::filesystem::path>& files) {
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
                };
                appendSelection(
                        selectedFormat->s_format->s_source,
                        selectedFormat->s_sourceFiles
                );
                for (std::size_t i = 0; i < selectedFormat->s_format->s_dependencies.size(); ++i)
                        appendSelection(
                                selectedFormat->s_format->s_dependencies[i],
                                selectedFormat->s_dependencies[i]
                        );

                Util::Log::log(message);

                for (const std::filesystem::path& file : selectedFormat->s_otherFiles)
                        Util::Log::warning(std::format("Ignoring unsupported import file: {}", file.string()));

                m_droppedFiles.clear();
        }
}
