#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "service.hpp"
#include "import_manager_events.hpp"

struct ImportFileFilter {
        std::string s_label;
        std::vector<std::string> s_extensions;
        bool s_required = false;
        bool s_multiple = false;
};

struct ImportFormatFilter {
        std::string s_name;
        ImportFileFilter s_source;
        std::vector<ImportFileFilter> s_dependencies;
};

class ImportManagerService final : public Service {
private:
        std::vector<std::filesystem::path> m_droppedFiles;
        std::vector<ImportFormatFilter> m_importFormats;

        void clearSelection();
        void importSelection();
        void publishViewState() const;

public:
        explicit ImportManagerService(EditorContext& editorContext);
        ~ImportManagerService() override;
};
