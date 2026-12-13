#include "ui_renderer.hpp"

#include "../window/window.hpp"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <utility>

#include "imgui_internal.h"
#include "core/util/util.hpp"
#include "ui_layout.hpp"

UIRenderer::UIRenderer(const Window &window) {
        GLFWwindow *const handle = window.getHandle();
        if (!handle || glfwGetCurrentContext() != handle) {
                Util::Log::error("UIRenderer requires the Window's OpenGL context to be current");
                return;
        }

        IMGUI_CHECKVERSION();
        m_context = ImGui::CreateContext();
        if (!m_context) {
                Util::Log::error("Failed to create ImGui context");
                return;
        }

        ImGuiIO &io = ImGui::GetIO();
        io.Fonts->AddFontFromFileTTF("assets/fonts/Inter-Regular.ttf", 18.0f);
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        io.IniFilename = nullptr;

        if (!ImGui_ImplGlfw_InitForOpenGL(handle, true)) {
                ImGui::DestroyContext(m_context);
                m_context = nullptr;

                Util::Log::error("Failed to initialize ImGui GLFW backend");
                return;
        }

        if (!ImGui_ImplOpenGL3_Init()) {
                ImGui_ImplGlfw_Shutdown();
                ImGui::DestroyContext(m_context);
                m_context = nullptr;

                Util::Log::error("Failed to initialize ImGui OpenGL backend");
                return;
        }

        setupStyle();
}

// SRC: https://github.com/ocornut/imgui/issues/707
void UIRenderer::setupStyle() {
        ImGuiStyle &style = ImGui::GetStyle();
        ImVec4 *colors = style.Colors;

        // --- 1. Sizing and Spacing (Clean & Balanced) ---
        style.WindowPadding = ImVec2(10.0f, 10.0f);
        style.FramePadding = ImVec2(6.0f, 4.0f);
        style.ItemSpacing = ImVec2(8.0f, 6.0f);
        style.ScrollbarSize = 14.0f;
        style.GrabMinSize = 12.0f;

        // --- 2. Borders & Rounding ---
        style.WindowRounding = 6.0f;
        style.FrameRounding = 4.0f;
        style.PopupRounding = 4.0f;
        style.ScrollbarRounding = 12.0f;
        style.GrabRounding = 4.0f;
        style.TabRounding = 4.0f;

        style.WindowBorderSize = 1.0f;
        style.FrameBorderSize = 1.0f;

        // --- 3. The Dracula Color Palette ---
        // Background: #282a36 | Selection: #44475a | Foreground: #f8f8f2
        // Comment: #6272a4    | Cyan: #8be9fd      | Green: #50fa7b
        // Orange: #ffb86c     | Pink: #ff79c6      | Purple: #bd93f9
        // Red: #ff5555        | Yellow: #f1fa8c

        // Text
        colors[ImGuiCol_Text] = ImVec4(0.97f, 0.97f, 0.95f, 1.00f); // #f8f8f2
        colors[ImGuiCol_TextDisabled] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f); // #6272a4

        // Backgrounds
        colors[ImGuiCol_WindowBg] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f); // #282a36
        colors[ImGuiCol_ChildBg] = ImVec4(0.16f, 0.16f, 0.21f, 0.00f);
        colors[ImGuiCol_PopupBg] = ImVec4(0.16f, 0.16f, 0.21f, 0.96f);

        // Borders
        colors[ImGuiCol_Border] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f); // #44475a
        colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

        // Frames (Inputs, etc.)
        colors[ImGuiCol_FrameBg] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f); // #44475a
        colors[ImGuiCol_FrameBgHovered] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f); // #6272a4
        colors[ImGuiCol_FrameBgActive] = ImVec4(0.48f, 0.55f, 0.74f, 1.00f);

        // Title Bars
        colors[ImGuiCol_TitleBg] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f); // Darker
        colors[ImGuiCol_TitleBgActive] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
        colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);

        // Menus
        colors[ImGuiCol_MenuBarBg] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);

        // Scrollbars
        colors[ImGuiCol_ScrollbarBg] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
        colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.48f, 0.55f, 0.74f, 1.00f);

        // Interactables
        colors[ImGuiCol_CheckMark] = ImVec4(0.31f, 0.98f, 0.48f, 1.00f); // #50fa7b (Green)
        colors[ImGuiCol_SliderGrab] = ImVec4(0.74f, 0.58f, 0.98f, 1.00f); // #bd93f9 (Purple)
        colors[ImGuiCol_SliderGrabActive] = ImVec4(0.84f, 0.68f, 1.00f, 1.00f);
        colors[ImGuiCol_Button] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
        colors[ImGuiCol_ButtonHovered] = ImVec4(1.00f, 0.72f, 0.42f, 1.00f);
        colors[ImGuiCol_ButtonActive] = ImVec4(0.72f, 0.52f, 0.3f, 1.00f);
        colors[ImGuiCol_Header] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
        colors[ImGuiCol_HeaderHovered] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
        colors[ImGuiCol_HeaderActive] = ImVec4(0.48f, 0.55f, 0.74f, 1.00f);

        // Tabs
        colors[ImGuiCol_Tab] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
        colors[ImGuiCol_TabHovered] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
        colors[ImGuiCol_TabSelected] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
        colors[ImGuiCol_TabDimmed] = ImVec4(0.13f, 0.14f, 0.18f, 1.00f);
        colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);

        // Tables
        colors[ImGuiCol_TableHeaderBg] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
        colors[ImGuiCol_TableBorderStrong] = ImVec4(0.38f, 0.45f, 0.64f, 1.00f);
        colors[ImGuiCol_TableBorderLight] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);

        // Misc
        colors[ImGuiCol_PlotLines] = ImVec4(0.55f, 0.91f, 0.99f, 1.00f); // #8be9fd (Cyan)
        colors[ImGuiCol_TextSelectedBg] = ImVec4(0.27f, 0.28f, 0.35f, 1.00f);
        colors[ImGuiCol_NavHighlight] = ImVec4(0.74f, 0.58f, 0.98f, 1.00f);

#ifdef IMGUI_HAS_DOCK
        colors[ImGuiCol_DockingPreview] = ImVec4(0.74f, 0.58f, 0.98f, 0.50f);
        colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.16f, 0.16f, 0.21f, 1.00f);
#endif
}

UIRenderer::~UIRenderer() {
        if (!m_context)
                return;

        ImGui::SetCurrentContext(m_context);
        if (m_frameStarted)
                ImGui::EndFrame();

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext(m_context);
}

UICaptureState UIRenderer::begin() {
        if (!m_context)
                return {};

        if (m_frameStarted) {
                Util::Log::warning("ImGui frame has already started");
                return {};
        }

        ImGui::SetCurrentContext(m_context);
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        m_frameStarted = true;
        const ImGuiIO &io = ImGui::GetIO();
        return {
                .mouse = io.WantCaptureMouse,
                .keyboard = io.WantCaptureKeyboard
        };
}

void UIRenderer::renderElement(
        UIElement &element,
        const bool parentEnabled,
        std::vector<std::function<void()> > &callbacks,
        const UIVector2 parentSize,
        const float scale,
        const UIRenderMode mode,
        const bool root
) {
        if (!element.visible)
                return;

        const bool enabled = parentEnabled && element.enabled;
        if (!enabled)
                ImGui::BeginDisabled();

        if (!element.id.empty())
                ImGui::PushID(element.id.c_str());

        if (root) {
                const ImGuiViewport *viewport = ImGui::GetMainViewport();
                const UIRect layout = resolveUILayout(
                        element,
                        {viewport->Pos.x, viewport->Pos.y},
                        {viewport->Size.x, viewport->Size.y}
                );
                const ImVec2 anchorPosition{
                        layout.position.x + layout.size.x * layout.pivot.x,
                        layout.position.y + layout.size.y * layout.pivot.y
                };

                ImGui::SetNextWindowPos(
                        anchorPosition,
                        mode == UIRenderMode::Editor ? ImGuiCond_FirstUseEver : ImGuiCond_Always,
                        {layout.pivot.x, layout.pivot.y}
                );
                if (element.size.x > 0.0f || element.size.y > 0.0f)
                        ImGui::SetNextWindowSize(
                                {layout.size.x, layout.size.y},
                                mode == UIRenderMode::Editor ? ImGuiCond_FirstUseEver : ImGuiCond_Always
                        );

                ImGui::PushStyleVar(
                        ImGuiStyleVar_WindowPadding,
                        element.type == UIType::Container
                                ? ImVec2(8.0f * scale, 8.0f * scale)
                                : ImVec2(0.0f, 0.0f)
                );
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {4.0f * scale, 3.0f * scale});
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {8.0f * scale, 4.0f * scale});

                ImGuiWindowFlags flags = ImGuiWindowFlags_NoSavedSettings;
                if (mode == UIRenderMode::Runtime) {
                        flags |= ImGuiWindowFlags_NoDecoration |
                                        ImGuiWindowFlags_NoDocking |
                                        ImGuiWindowFlags_NoMove |
                                        ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoFocusOnAppearing;
                }
                if (element.type != UIType::Container)
                        flags |= ImGuiWindowFlags_NoBackground;
                if (element.type == UIType::Text)
                        flags |= ImGuiWindowFlags_NoInputs;
                if (element.size.x <= 0.0f && element.size.y <= 0.0f)
                        flags |= ImGuiWindowFlags_AlwaysAutoResize;

                std::string title = element.id.empty() ? "Runtime UI" : element.id;
                title += "##runtime_ui";

                const bool visible = ImGui::Begin(title.c_str(), nullptr, flags);
                if (visible) {
                        ImGui::SetWindowFontScale(scale);

                        switch (element.type) {
                                case UIType::Container: {
                                        const UIVector2 childArea{
                                                element.size.x > 16.0f ? element.size.x - 16.0f : 0.0f,
                                                element.size.y > 16.0f ? element.size.y - 16.0f : 0.0f
                                        };
                                        for (std::size_t i = 0; i < element.children.size(); ++i) {
                                                ImGui::PushID(static_cast<int>(i));
                                                renderElement(element.children[i], enabled, callbacks, childArea, scale,
                                                              mode, false);
                                                ImGui::PopID();
                                        }
                                        break;
                                }
                                case UIType::Text:
                                        ImGui::TextUnformatted(
                                                element.text.data(),
                                                element.text.data() + element.text.size()
                                        );
                                        break;
                                case UIType::Button:
                                        if (ImGui::Button(
                                                    element.text.c_str(),
                                                    {element.size.x * scale, element.size.y * scale}
                                            ) && element.onClick) {
                                                callbacks.push_back(element.onClick);
                                        }
                                        break;
                                case UIType::Checkbox:
                                        if (ImGui::Checkbox(element.text.c_str(), &element.checked) && element.onClick)
                                                callbacks.push_back(element.onClick);
                                        break;
                        }
                }

                ImGui::End();
                ImGui::PopStyleVar(3);
        } else if (element.type == UIType::Container) {
                const ImVec2 cursorStart = ImGui::GetCursorStartPos();
                const auto [x, y] = resolveUIElementPosition(element, parentSize);
                ImGui::SetCursorPos({
                        cursorStart.x + x * scale,
                        cursorStart.y + y * scale
                });

                const bool visible = ImGui::BeginChild(
                        "##runtime_ui_container",
                        {element.size.x * scale, element.size.y * scale},
                        ImGuiChildFlags_None,
                        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking
                );
                if (visible) {
                        ImGui::SetWindowFontScale(scale);
                        const UIVector2 childArea{
                                element.size.x > 16.0f ? element.size.x - 16.0f : 0.0f,
                                element.size.y > 16.0f ? element.size.y - 16.0f : 0.0f
                        };
                        for (std::size_t i = 0; i < element.children.size(); ++i) {
                                ImGui::PushID(static_cast<int>(i));
                                renderElement(element.children[i], enabled, callbacks, childArea, scale, mode, false);
                                ImGui::PopID();
                        }
                }
                ImGui::EndChild();
        } else {
                const ImVec2 cursorStart = ImGui::GetCursorStartPos();
                const auto [x, y] = resolveUIElementPosition(element, parentSize);
                ImGui::SetCursorPos({
                        cursorStart.x + x * scale,
                        cursorStart.y + y * scale
                });

                switch (element.type) {
                        case UIType::Text:
                                ImGui::TextUnformatted(
                                        element.text.data(),
                                        element.text.data() + element.text.size()
                                );
                                break;
                        case UIType::Button:
                                if (ImGui::Button(
                                            element.text.c_str(),
                                            {element.size.x * scale, element.size.y * scale}
                                    ) && element.onClick) {
                                        callbacks.push_back(element.onClick);
                                }
                                break;
                        case UIType::Checkbox:
                                if (ImGui::Checkbox(element.text.c_str(), &element.checked) && element.onClick)
                                        callbacks.push_back(element.onClick);
                                break;
                        case UIType::Container:
                                break;
                }
        }

        if (!element.id.empty())
                ImGui::PopID();

        if (!enabled)
                ImGui::EndDisabled();
}

void UIRenderer::renderRuntimeUI(std::vector<UIElement> &elements, const UIRenderMode mode) {
        if (!m_frameStarted) {
                Util::Log::warning("Cannot render runtime UI outside an ImGui frame");
                return;
        }

        ImGui::SetCurrentContext(m_context);
        const ImGuiViewport *viewport = ImGui::GetMainViewport();
        if (!viewport || viewport->Size.y <= 0.0f)
                return;

        const float scale = viewport->Size.y / UI_LOGICAL_CANVAS_HEIGHT;
        std::vector<std::function<void()> > callbacks;
        const UIVector2 logicalViewportSize{
                .x = viewport->Size.x / scale,
                .y = UI_LOGICAL_CANVAS_HEIGHT
        };

        for (std::size_t i = 0; i < elements.size(); ++i) {
                ImGui::PushID(static_cast<int>(i));
                renderElement(elements[i], true, callbacks, logicalViewportSize, scale, mode, true);
                ImGui::PopID();
        }

        for (const auto &callback: callbacks)
                callback();
}

void UIRenderer::renderEditorDockSpace(const unsigned int dockSpaceId) const {
        if (!m_frameStarted)
                return;

        ImGui::SetCurrentContext(m_context);
        ImGui::DockSpaceOverViewport(
                dockSpaceId,
                ImGui::GetMainViewport(),
                ImGuiDockNodeFlags_PassthruCentralNode
        );
}

UICaptureState UIRenderer::end() {
        if (!m_context || !m_frameStarted) {
                Util::Log::warning("Cannot end an ImGui frame that has not started");
                return {};
        }

        ImGui::SetCurrentContext(m_context);
        const ImGuiIO &io = ImGui::GetIO();
        const UICaptureState capture{
                .mouse = io.WantCaptureMouse,
                .keyboard = io.WantCaptureKeyboard
        };

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        m_frameStarted = false;
        return capture;
}
