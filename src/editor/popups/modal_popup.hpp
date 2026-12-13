#pragma once

#include <string>
#include <utility>

#include "imgui.h"

class ModalPopup {
private:
        std::string m_popupId;
        bool m_openRequested = false;

public:
        virtual ~ModalPopup() = default;

        void render() {
                if (m_openRequested) {
                        ImGui::OpenPopup(m_popupId.c_str());
                        m_openRequested = false;
                }

                if (ImGui::BeginPopupModal(m_popupId.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                        renderContents();
                        ImGui::EndPopup();
                }
        }

protected:
        explicit ModalPopup(std::string popupId) : m_popupId(std::move(popupId)) {
        }

        void requestOpen() { m_openRequested = true; }

        virtual void renderContents() = 0;
};