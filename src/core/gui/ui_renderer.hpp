#pragma once

#include <functional>
#include <vector>

#include "ui_element.hpp"

class Window;
struct ImGuiContext;

struct UICaptureState {
        bool mouse = false;
        bool keyboard = false;
};

enum class UIRenderMode {
        Editor,
        Runtime
};

class UIRenderer {
private:
        ImGuiContext *m_context = nullptr;
        bool m_frameStarted = false;

        void renderElement(
                UIElement &element,
                bool parentEnabled,
                std::vector<std::function<void()> > &callbacks,
                UIVector2 parentSize,
                float scale,
                UIRenderMode mode,
                bool root
        );

        void setupStyle();

public:
        explicit UIRenderer(const Window &window);

        ~UIRenderer();

        UIRenderer(const UIRenderer &) = delete;

        UIRenderer &operator=(const UIRenderer &) = delete;

        UIRenderer(UIRenderer &&) = delete;

        UIRenderer &operator=(UIRenderer &&) = delete;

        UICaptureState begin();

        void renderRuntimeUI(std::vector<UIElement> &elements, UIRenderMode mode);

        void renderEditorDockSpace(unsigned int dockSpaceId) const;

        UICaptureState end();
};
