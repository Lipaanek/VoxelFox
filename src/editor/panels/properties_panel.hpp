#pragma once

#include "panel.hpp"
#include "../services/resource_picker_service.hpp"

#include <array>

#include "editor/popups/file_rename_popup.hpp"

struct EditorContext;

class PropertiesPanel final : public Panel {
private:
        EditorContext &m_editorContext;
        ResourcePickerService m_resourcePickerService;
        std::array<char, 256> m_resourceSearch{};

public:
        explicit PropertiesPanel(EditorContext &editorContext);

protected:
        void renderPanel() override;
};
