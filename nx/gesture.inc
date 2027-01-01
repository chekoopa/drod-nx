#include "touch.h"
#include "movement.h"

static NxTap panel;
void nxCancelTouch() { panel=NxTap{}; }

// A null handler is the standalone campaign chooser.
bool nxTouch(CEventHandlerWidget* host,int& tx,int& ty) {
    extern bool nxReadPanel(unsigned&,unsigned&,int&,int&);
    extern Movement nxMotion;
    unsigned count,id;
    int x,y;
    if (!nxReadPanel(count,id,x,y)) return false;
    static bool eligible=false;
    static UINT room=0,turn=0;
    const bool starting=panel.ready && count==1;
    if (starting) eligible=nxMotion.swipe && host && host->GetType()==WT_Screen &&
        static_cast<CScreen*>(host)->GetScreenType()==SCR_Game;
    if (panel.sample(host,count,id,x,y,tx,ty,eligible,SDL_GetTicks())) return true;
    if (!eligible || (!panel.tracking && !panel.swiped && !panel.rotation)) return false;

    auto screen=static_cast<CGameScreen*>(host);
    auto game=screen->GetCurrentGame();
    if (!game || !game->bIsGameActive || !game->pRoom || game->dwCutScene ||
            screen->bShowingBigMap || screen->bShowingCutScene ||
            screen->bNeedToProcessDelayedQuestions || game->IsPlayerAnsweringQuestions() ||
            game->swordsman.wPlacingDoubleType ||
            (count && !panel.side && host->GetWidgetContainingCoords((x-160)*16/15,y*16/15,WT_Unspecified)
                !=screen->pRoomWidget)) {
        eligible=false;
        return false;
    }
    if (starting) {
        room=game->pRoom->dwRoomID;
        turn=game->wTurnNo;
    }
    if (room!=game->pRoom->dwRoomID || turn!=game->wTurnNo) eligible=false;
    if (eligible && (panel.swiped || panel.rotation)) {
        eligible=false;
        nxMotion.stop();
        extern bool laptopControls;
        extern SDL_Keycode nxStepKey(bool,int);
        SDL_KeyboardEvent key{};
        key.type=SDL_KEYDOWN;
        key.state=SDL_PRESSED;
        key.keysym.sym=panel.rotation ? (panel.rotation<0 ? SDLK_q : SDLK_w)
                                      : nxStepKey(laptopControls,panel.direction());
        key.keysym.scancode=SDL_GetScancodeFromKey(key.keysym.sym);
        // A single command, with no keyboard repeat or event queued across screens.
        screen->OnKeyDown(screen->GetTagNo(),key);
    }
    return false;
}
