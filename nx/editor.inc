// The Joy-Con rectangle is deferred until release. Capture it directly so
// copying never places the active brush or starts a mouse drag in a dialog.
void CEditRoomScreen::NxRegion(SDL_Keycode key,int ax,int ay,int x,int y) {
    if (this->eState!=ES_PLACING || !pRoom) return;
    const int left=pRoomWidget->GetX(),top=pRoomWidget->GetY();
    if (x<left || y<top || ax<left || ay<top) return;
    const UINT col=(x-left)/CBitmapManager::CX_TILE,row=(y-top)/CBitmapManager::CY_TILE;
    const UINT firstCol=(ax-left)/CBitmapManager::CX_TILE,firstRow=(ay-top)/CBitmapManager::CY_TILE;
    if (!pRoom->IsValidColRow(col,row) || !pRoom->IsValidColRow(firstCol,firstRow)) return;
    if (key==SDLK_F20) {
        if (!pCopyRoom || wCopyX1==UINT(-1)) return;
        pRoomWidget->wEndX=col;
        pRoomWidget->wEndY=row;
        ReadyToPasteRegion();
    } else {
        pRoomWidget->wMidX=std::min(firstCol,col);
        pRoomWidget->wMidY=std::min(firstRow,row);
        pRoomWidget->wEndX=std::max(firstCol,col);
        pRoomWidget->wEndY=std::max(firstRow,row);
        CaptureRegion(key==SDLK_F15,false);
    }
    RequestPaint();
}
