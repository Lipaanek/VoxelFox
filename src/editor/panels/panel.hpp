#pragma once

#include <string>
#include <utility>

#include "imgui.h"

class Panel {
private:
        std::string m_title;
        ImGuiWindowFlags m_windowFlags;

public:
        explicit Panel(
                std::string title,
                const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_None
        )
                : m_title(std::move(title)), m_windowFlags(windowFlags) {
        }

        virtual ~Panel() = default;

        virtual void render() {
                ImGui::Begin(m_title.c_str(), nullptr, m_windowFlags);

                renderPanel();

                ImGui::End();
        }

protected:
        virtual void renderPanel() = 0;
};