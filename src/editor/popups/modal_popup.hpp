#pragma once

#include <string>
#include <utility>

#include "imgui.h"

class ModalPopup {
private:
        std::string m_popupId;
        ImVec2 m_windowSize;
        ImGuiWindowFlags m_windowFlags;
        bool m_openRequested = false;

public:
        virtual ~ModalPopup() = default;

        void render() {
                if (m_openRequested) {
                        ImGui::OpenPopup(m_popupId.c_str());
                        if (m_windowSize.x > 0.0f && m_windowSize.y > 0.0f)
                                ImGui::SetNextWindowSize(m_windowSize, ImGuiCond_Appearing);
                        m_openRequested = false;
                }

                if (ImGui::BeginPopupModal(m_popupId.c_str(), nullptr, m_windowFlags)) {
                        renderContents();
                        ImGui::EndPopup();
                }
        }

protected:
        explicit ModalPopup(
                std::string popupId,
                const ImVec2 windowSize = ImVec2(0.0f, 0.0f),
                const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_AlwaysAutoResize
        )
                : m_popupId(std::move(popupId)),
                  m_windowSize(windowSize),
                  m_windowFlags(windowFlags) {
        }

        void requestOpen() { m_openRequested = true; }

        virtual void renderContents() = 0;
};