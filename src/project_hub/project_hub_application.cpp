#include "project_hub_application.hpp"

#include "core/input/input_system.hpp"
#include "core/util/util.hpp"
#include "platform/editor_launcher.hpp"
#include "tinyfiledialogs.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <format>

#include "imgui.h"

namespace {
        template<std::size_t Size>
        void setInputValue(std::array<char, Size> &buffer, const std::string &value) {
                buffer.fill('\0');
                const std::size_t copySize = std::min(value.size(), buffer.size() - 1);
                std::copy_n(value.data(), copySize, buffer.data());
        }

        std::string getDefaultParentFolder() {
                const char *userProfile = std::getenv("USERPROFILE");
                if (!userProfile || *userProfile == '\0')
                        return {};

                const Path documents = Path(userProfile) / "Documents";
                if (std::filesystem::is_directory(documents))
                        return documents.string();

                const Path profile(userProfile);
                return std::filesystem::is_directory(profile) ? profile.string() : std::string{};
        }
}

ProjectHubApplication::ProjectHubApplication(const EnvironmentObjects &objects)
        : Environment(objects), m_uiRenderer(objects.s_window) {
                
        setInputValue(m_projectName, "New Game Project");
        setInputValue(m_parentFolder, getDefaultParentFolder());
}

void ProjectHubApplication::update(const float) {
}

void ProjectHubApplication::render() {
        const UICaptureState before = m_uiRenderer.begin();
        m_inputSystem.setUICapture(before.mouse, before.keyboard);

        const ImGuiViewport *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(viewport->Size, ImGuiCond_Always);
        constexpr ImGuiWindowFlags hubWindowFlags =
                ImGuiWindowFlags_NoDecoration |
                ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoSavedSettings;
                
        if (ImGui::Begin("VoxelFox Project Hub", nullptr, hubWindowFlags))
                renderContents();
        ImGui::End();

        const UICaptureState after = m_uiRenderer.end();
        m_inputSystem.setUICapture(after.mouse, after.keyboard);
}

void ProjectHubApplication::renderContents() {
        ImGui::TextUnformatted("Open or create a VoxelFox project.");
        ImGui::Spacing();

        ImGui::TextUnformatted("Project name");
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputText("##project_name", m_projectName.data(), m_projectName.size());

        ImGui::TextUnformatted("Parent folder");
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint(
                "##project_parent",
                "Select a parent folder",
                m_parentFolder.data(),
                m_parentFolder.size()
        );
        ImGui::SameLine();
        if (ImGui::Button("Browse...")) {
                const char *selectedFolder = tinyfd_selectFolderDialog(
                        "Choose Project Parent Folder",
                        m_parentFolder.data()
                );
                if (selectedFolder)
                        setInputValue(m_parentFolder, selectedFolder);
        }

        if (m_projectName[0] != '\0' && m_parentFolder[0] != '\0') {
                const Path projectFile =
                        Path(m_parentFolder.data()) /
                        m_projectName.data() /
                        "project.vfp";
                ImGui::TextWrapped("New project: %s", projectFile.string().c_str());
        }

        if (ImGui::Button("Create Project", ImVec2(180.0f, 0.0f))) {
                try {
                        const Path projectFile = m_projectHubService.createProject(
                                Path(m_parentFolder.data()),
                                m_projectName.data()
                        );
                        if (projectFile.empty()) {
                                m_error = "Could not create project; see the log for details.";
                                return;
                        }
                        launchEditor(projectFile);
                } catch (const std::exception &error) {
                        m_error = error.what();
                        Util::Log::error(std::format("Could not create project: {}", error.what()));
                }
        }

        ImGui::SameLine();
        if (ImGui::Button("Open Project", ImVec2(180.0f, 0.0f))) {
                const char *filters[]{"*.vfp"};
                const char *selectedFile = tinyfd_openFileDialog(
                        "Open VoxelFox Project",
                        "",
                        1,
                        filters,
                        "VoxelFox project",
                        0
                );
                if (selectedFile) {
                        try {
                                const Path projectFile = m_projectHubService.validateProjectFile(selectedFile);
                                if (projectFile.empty()) {
                                        m_error = "Could not validate project; see the log for details.";
                                        return;
                                }
                                launchEditor(projectFile);
                        } catch (const std::exception &error) {
                                m_error = error.what();
                                Util::Log::error(std::format("Could not open project: {}", error.what()));
                        }
                }
        }

        if (!m_pendingProjectFile.empty()) {
                ImGui::SameLine();
                if (ImGui::Button("Retry Editor Launch"))
                        launchEditor(m_pendingProjectFile);
        }

        if (!m_error.empty()) {
                ImGui::Spacing();
                ImGui::TextWrapped("%s", m_error.c_str());
        }
}

void ProjectHubApplication::launchEditor(const Path &projectFile) {
        m_pendingProjectFile = projectFile;
        try {
                Platform::launchEditor(projectFile);
                m_pendingProjectFile.clear();
                m_error.clear();
                m_exitRequested = true;
        } catch (const std::exception &error) {
                m_error = error.what();
                Util::Log::error(std::format("Could not launch editor: {}", error.what()));
        }
}

bool ProjectHubApplication::shouldExit() const {
        return m_exitRequested;
}
