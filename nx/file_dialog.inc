// Compiled in FileDialogWidget.cpp, where the engine defines the list tags.
void nxFocusImport(CFileDialogWidget& dialog) {
    auto* files=static_cast<CListBoxWidget*>(dialog.GetWidget(TAG_FILE_LBOX));
    dialog.SelectWidget(files->GetItemCount() ? TAG_FILE_LBOX : TAG_DIR_LBOX,false);
}

bool nxFileKey(CEventHandlerWidget& host,const SDL_KeyboardEvent& event) {
    if (event.keysym.sym!=SDLK_RETURN || host.GetType()!=WT_Dialog) return false;
    auto* dialog=dynamic_cast<CFileDialogWidget*>(&host);
    auto* current=host.GetSelectedWidget();
    if (!dialog || !current || current->GetType()!=WT_ListBox) return false;
    auto* list=static_cast<CListBoxWidget*>(current);
    switch (current->GetTagNo()) {
        case TAG_DIR_LBOX:
            if (list->GetItemCount()) {
                if (!list->ItemIsSelected()) list->SelectLine(0);
                host.OnKeyDown(TAG_DIR_LBOX,event);
                nxFocusImport(*dialog);
            }
            return true;
        case TAG_EXTENSION_LBOX:
            nxFocusImport(*dialog);
            return true;
        case TAG_FILE_LBOX:
            if (!list->ItemIsSelected()) {
                nxFocusImport(*dialog);
                return true;
            }
            // Only the file list may use the dialog's normal OK action.
            return false;
        default: return false;
    }
}
