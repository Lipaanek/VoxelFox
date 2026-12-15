#include "import_manager_window.hpp"

#include <cstddef>
#include <utility>

#include "core/engine_global.hpp"
#include "../editor_context.hpp"

ImportManagerWindow::ImportManagerWindow(EditorContext& editorContext)
        : GuiWindow("Import Manager", ImGuiWindowFlags_NoDocking),
          m_editorContext(editorContext) {
        i_engineEventBus.subscribe<FilesDroppedEvent>(
                "engine.input.files_dropped",
                [this](const FilesDroppedEvent& event) {
                        m_pendingDrops.push_back(PendingDrop { event.s_x, event.s_y, event.s_files });
                },
                this
        );
        m_editorContext.s_eventBus.subscribe<ImportManagerStateChangedEvent>(
                ImportManagerEventNames::StateChanged,
                [this](const ImportManagerStateChangedEvent& event) {
                        m_viewState = event.s_state;
                },
                this
        );
}

ImportManagerWindow::~ImportManagerWindow() {
        i_engineEventBus.unsubscribeOwner(this);
        m_editorContext.s_eventBus.unsubscribeOwner(this);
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
        std::vector<std::filesystem::path> acceptedFiles;
        for (const PendingDrop& drop : m_pendingDrops) {
                const ImVec2 dropPosition(
                        viewportPos.x + static_cast<float>(drop.x),
                        viewportPos.y + static_cast<float>(drop.y)
                );
                if (dropPosition.x < targetMin.x || dropPosition.x > targetMax.x
                    || dropPosition.y < targetMin.y || dropPosition.y > targetMax.y)
                        continue;

                acceptedFiles.insert(acceptedFiles.end(), drop.files.begin(), drop.files.end());
        }
        m_pendingDrops.clear();
        if (!acceptedFiles.empty()) {
                m_editorContext.s_eventBus.emit(
                        ImportManagerEventNames::FilesAccepted,
                        ImportFilesAcceptedEvent(std::move(acceptedFiles))
                );
        }

        ImGui::Separator();
        if (m_viewState.s_stagedFileCount == 0) {
                ImGui::TextDisabled("No files staged.");
        } else {
                ImGui::Text("Staged source files");
                ImGui::SameLine();
                if (ImGui::SmallButton("Clear")) {
                        m_editorContext.s_eventBus.emit(
                                ImportManagerEventNames::ClearRequested,
                                ImportClearRequestedEvent {}
                        );
                        return;
                }

                if (m_viewState.s_ambiguousFormat) {
                        ImGui::TextColored(
                                ImVec4(1.0f, 0.65f, 0.25f, 1.0f),
                                "Files from multiple resource types are staged. Import one type at a time."
                        );
                } else if (!m_viewState.s_selection) {
                        ImGui::TextDisabled(
                                "No supported resource files detected (%zu staged).",
                                m_viewState.s_stagedFileCount
                        );
                } else {
                        const ImportFormatViewState& format = *m_viewState.s_selection;
                        const ImportFileGroupViewState& source = format.s_source;
                        ImGui::Text("Resource type: %s", format.s_name.c_str());

                        if (source.s_files.size() == 1) {
                                ImGui::TextWrapped(
                                        "%s: %s",
                                        source.s_label.c_str(),
                                        source.s_files.front().filename().string().c_str()
                                );
                        } else if (source.s_files.empty()) {
                                ImGui::TextDisabled(
                                        "%s: %s",
                                        source.s_label.c_str(),
                                        source.s_required ? "required" : "not provided"
                                );
                        } else {
                                ImGui::TextColored(
                                        ImVec4(1.0f, 0.65f, 0.25f, 1.0f),
                                        "%s: %zu files",
                                        source.s_label.c_str(),
                                        source.s_files.size()
                                );
                                for (const std::filesystem::path& file : source.s_files)
                                        ImGui::TextWrapped("%s", file.filename().string().c_str());
                        }

                        for (const ImportFileGroupViewState& dependency : format.s_dependencies) {
                                const std::vector<std::filesystem::path>& files = dependency.s_files;
                                if (files.size() == 1) {
                                        ImGui::TextWrapped(
                                                "%s: %s",
                                                dependency.s_label.c_str(),
                                                files.front().filename().string().c_str()
                                        );
                                } else if (files.empty()) {
                                        ImGui::TextDisabled(
                                                "%s: %s",
                                                dependency.s_label.c_str(),
                                                dependency.s_required ? "required" : "optional"
                                        );
                                } else if (!dependency.s_multiple) {
                                        ImGui::TextColored(
                                                ImVec4(1.0f, 0.65f, 0.25f, 1.0f),
                                                "%s: only one file is supported (%zu found)",
                                                dependency.s_label.c_str(),
                                                files.size()
                                        );
                                } else {
                                        ImGui::Text("%s: %zu files", dependency.s_label.c_str(), files.size());
                                        for (const std::filesystem::path& file : files)
                                                ImGui::TextWrapped("%s", file.filename().string().c_str());
                                }
                        }

                        if (format.s_ignoredFileCount > 0) {
                                ImGui::TextDisabled(
                                        "%zu file(s) are not used by this resource and will be ignored.",
                                        format.s_ignoredFileCount
                                );
                        }
                }
        }

        ImGui::Separator();
        ImGui::BeginDisabled(!m_viewState.s_canImport);
        const bool importRequested = ImGui::Button("Import", ImVec2(-1.0f, 0.0f));
        ImGui::EndDisabled();

        if (importRequested && m_viewState.s_canImport) {
                m_editorContext.s_eventBus.emit(
                        ImportManagerEventNames::ImportRequested,
                        ImportRequestedEvent {}
                );
        }
}
