#include "import_manager_window.hpp"

ImportManagerWindow::ImportManagerWindow(EditorContext& ctx) : GuiWindow("Import Manager"), m_editorContext(ctx) {
        i_engineEventBus.subscribe<FilesDroppedEvent>("engine.input.files_dropped", [this](FilesDroppedEvent e) {
                m_filesDroppedEvent = &e;
        }, this);
}

ImportManagerWindow::~ImportManagerWindow() {
        i_engineEventBus.unsubscribeOwner(this);
}

void ImportManagerWindow::renderWindow() {

}
