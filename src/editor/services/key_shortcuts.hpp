#pragma once

#include <vector>

#include "imgui.h"
#include "service.hpp"

struct Shortcut {
        ImGuiKeyChord key;
        bool* trigger;
};

class KeyShortcuts : public Service {
private:
        std::vector<Shortcut> m_shortcuts {};

public:
        explicit KeyShortcuts(EditorContext& editorContext);
        ~KeyShortcuts() override = default;

        void start() override;
        void process() override;
};