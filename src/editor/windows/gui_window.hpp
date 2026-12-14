#pragma once

#include <string>
#include "imgui.h"

class GuiWindow {
        std::string m_title;
        ImGuiWindowFlags m_windowFlags;

public:
        explicit GuiWindow(std::string title, const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_None)
                : m_title(std::move(title)), m_windowFlags(windowFlags) {}

        virtual ~GuiWindow() = default;

        virtual void render(bool& isOpen) {
                if (!isOpen)
                        return;

                if (ImGui::Begin(m_title.c_str(), &isOpen, m_windowFlags))
                        renderWindow();

                ImGui::End();
        }

protected:
        virtual void renderWindow() = 0;
};
