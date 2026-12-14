#pragma once

#include <string>
#include "imgui.h"

class GuiWindow {
        std::string m_title;

public:
        explicit GuiWindow(std::string title)
                : m_title(std::move(title)) {}

        virtual ~GuiWindow() = default;

        virtual void render() {
                ImGui::Begin(m_title.c_str());

                renderWindow();

                ImGui::End();
        }

protected:
        virtual void renderWindow() = 0;
};
