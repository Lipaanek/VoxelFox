#pragma once

enum class ActionType {
        Bool,
        Axis
};

enum class InputSource {
        Key,
        MouseButton,
        MouseAxis,
        ScrollAxis
};

enum class InputMapScope {
        Editor,
        Runtime
};

struct Binding {
        ActionType s_type;
        InputSource s_src;
        int s_key = 0; // GLFW_KEY_*
        int s_button = 0; // GLFW_MOUSE_BUTTON_*
        int s_axis = 0; // 0 = X; 1 = Y
        float s_scale = 1.0f;
};