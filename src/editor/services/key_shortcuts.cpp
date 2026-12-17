#include "key_shortcuts.hpp"

#include "../editor_context.hpp"

KeyShortcuts::KeyShortcuts(EditorContext& editorContext)
        : Service(editorContext) {}

void KeyShortcuts::start() {
        m_shortcuts.emplace_back(Shortcut {
                .key = ImGuiMod_Ctrl | ImGuiKey_S,
                .trigger = &m_editorContext.s_windowStates.s_saveScene
        });
        m_shortcuts.emplace_back(Shortcut {
                .key = ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S,
                .trigger = &m_editorContext.s_windowStates.s_saveSceneAs
        });
        m_shortcuts.emplace_back(Shortcut {
                .key = ImGuiMod_Ctrl | ImGuiKey_O,
                .trigger = &m_editorContext.s_windowStates.s_openScene
        });
        m_shortcuts.emplace_back(Shortcut {
                .key = ImGuiMod_Ctrl | ImGuiKey_I,
                .trigger = &m_editorContext.s_windowStates.s_showImportManager
        });
}

void KeyShortcuts::update() {
        for (auto [key, trigger] : m_shortcuts) {
                if (ImGui::IsKeyChordPressed(key)) {
                        *trigger = true;
                }
        }
}
