#include "focus.h"
#include "DROD/WorldMapWidget.h"
#include "DROD/BrowserScreen.h"
#include "DROD/DrodScreenManager.h"
#include "DROD/EditRoomScreen.h"
#include "FrontEndLib/TabbedMenuWidget.h"
#include "FrontEndLib/TextBoxWidget.h"
#include "FrontEndLib/ListBoxWidget.h"
#include "pointer.h"

static NxPointer pointer;
static CEventHandlerWidget* pointerHost=nullptr;

void nxPoint(CEventHandlerWidget* host) {
    if (pointerHost!=host) pointer.hide();
    pointerHost=host;
    if (!host) return;
    if (host->GetType()==WT_Screen) {
        auto screen=static_cast<CScreen*>(host)->GetScreenType();
        if (screen==SCR_Game || screen==SCR_Demo || screen==SCR_LevelStart ||
            screen==SCR_WinStart || screen==SCR_WorldMap || screen==SCR_Browser) return;
    }
    extern bool nxPointerSample(int&,int&,int&,int&);
    int x,y,click,held;
    if (!nxPointerSample(x,y,click,held)) { pointer.hide(); return; }
    const int oldX=int(pointer.x),oldY=int(pointer.y);
    if (!pointer.move(SDL_GetTicks(),x,y,click) && !click && !pointer.drag) return;
    // Keep an unfinished rectangle out of the engine across focus changes.
    // Only the room canvas supports a drag, buttons get one complete click.
    const bool canvas=host->GetType()==WT_Screen &&
        static_cast<CScreen*>(host)->GetScreenType()==SCR_EditRoom &&
        host->GetWidgetContainingCoords(int(pointer.x),int(pointer.y),WT_Room);
    int startX=int(pointer.x),startY=int(pointer.y);
    if (pointer.drag) {
        if (held & SDL_BUTTON(pointer.drag)) return;
        click=pointer.drag;
        pointer.drag=0;
        if (!canvas) return;
        startX=pointer.anchorX;
        startY=pointer.anchorY;
    } else if (canvas && click) {
        pointer.begin(click);
        return;
    }
    SDL_Event event{};
    event.type=SDL_MOUSEMOTION;
    event.motion.x=startX;
    event.motion.y=startY;
    event.motion.xrel=event.motion.x-oldX;
    event.motion.yrel=event.motion.y-oldY;
    host->HandleEvent(event);
    if (!click || host->IsDeactivating() || host!=pointerHost) return;
    event=SDL_Event{};
    event.type=SDL_MOUSEBUTTONDOWN;
    event.button.button=click;
    event.button.state=SDL_PRESSED;
    event.button.x=startX;
    event.button.y=startY;
    host->HandleEvent(event);
    if (host->IsDeactivating() || host!=pointerHost) return;
    if (startX!=int(pointer.x) || startY!=int(pointer.y)) {
        SDL_Event drag{};
        drag.type=SDL_MOUSEMOTION;
        drag.motion.state=SDL_BUTTON(click);
        drag.motion.x=event.button.x=int(pointer.x);
        drag.motion.y=event.button.y=int(pointer.y);
        drag.motion.xrel=drag.motion.x-startX;
        drag.motion.yrel=drag.motion.y-startY;
        host->HandleEvent(drag);
        if (host->IsDeactivating() || host!=pointerHost) return;
    }
    event.type=SDL_MOUSEBUTTONUP;
    event.button.state=SDL_RELEASED;
    host->HandleEvent(event);
}

static CWorldMapWidget* nxWorldMap(CEventHandlerWidget& host) {
    if (host.GetType()!=WT_Screen || static_cast<CScreen&>(host).GetScreenType()!=SCR_WorldMap)
        return nullptr;
    return static_cast<CWorldMapWidget*>(host.GetWidget(1010)); // TAG_WORLDMAP
}

static FocusRect nxRect(CWidget* w) {
    if (w->GetType()==WT_TabbedMenu) {
        const auto r=static_cast<CTabbedMenuWidget*>(w)->SelectedTabRect();
        return {r.x,r.y,r.w,r.h};
    }
    return {w->GetX(),w->GetY(),int(w->GetW()),int(w->GetH())};
}

// Only handle Joy-Con input. Physical keyboards and touch retain the engine path.
bool nxRoute(CEventHandlerWidget& host, const std::list<CWidget*>& widgets, SDL_KeyboardEvent& e) {
    auto& key=e.keysym.sym;
    const int screen=host.GetType()==WT_Screen ? int(static_cast<CScreen&>(host).GetScreenType()) : -1;
    if (screen==SCR_EditRoom && pointerHost==&host && pointer.visible) {
        const bool capture=pointer.drag==SDL_BUTTON_LEFT && (key==SDLK_F15 || key==SDLK_F16);
        if (capture || (key==SDLK_F20 && !pointer.drag)) {
            pointer.drag=0;
            static_cast<CEditRoomScreen&>(host).NxRegion(key,
                capture ? pointer.anchorX : int(pointer.x),capture ? pointer.anchorY : int(pointer.y),
                int(pointer.x),int(pointer.y));
            return true;
        }
    }
    if (key==SDLK_F20) return true;
    pointer.hide();
    auto command=[&](SDL_Keycode code,Uint16 mod=0) {
        auto event=e;
        event.keysym.sym=code;
        event.keysym.scancode=SDL_GetScancodeFromKey(code);
        event.keysym.mod=mod;
        host.OnKeyDown(host.GetTagNo(),event);
        return true;
    };
    if (screen==SCR_Demo) {
        switch (key) {
            case SDLK_RETURN: return command(SDLK_KP_5);
            case SDLK_F13: case SDLK_LEFT: return command(SDLK_LEFT);
            case SDLK_F14: case SDLK_RIGHT: return command(SDLK_RIGHT);
            case SDLK_F15: return command(SDLK_KP_7);
            case SDLK_F16: return command(SDLK_RETURN);
            case SDLK_UP: case SDLK_DOWN: case SDLK_ESCAPE: return command(key);
            default: return true;
        }
    }
    if ((screen==SCR_EditRoom || screen==SCR_EditSelect) && key==SDLK_F17)
        return command(SDLK_F5);
    if (screen==SCR_EditRoom && (key==SDLK_F13 || key==SDLK_F14))
        return command(key==SDLK_F13 ? SDLK_q : SDLK_w);
    if (screen==SCR_EditSelect && (key==SDLK_F18 || key==SDLK_F19))
        return command(key==SDLK_F18 ? SDLK_F3 : SDLK_F4);
    if (screen==SCR_EditRoom && (key==SDLK_F18 || key==SDLK_F19))
        return command(key==SDLK_F18 ? SDLK_z : SDLK_y,KMOD_LCTRL);
    if (host.GetType()==WT_Screen && static_cast<CScreen&>(host).GetScreenType()==SCR_Browser &&
        static_cast<CBrowserScreen&>(host).HelpKey(key)) return true;
    if (key==SDLK_F17 || key==SDLK_F18 || key==SDLK_F19) return true;
    if (auto map=nxWorldMap(host)) return map->nxMapKey(key);
    auto current=host.GetSelectedWidget();
    if (current && !current->IsVisible(true)) current=nullptr;
    auto type=current ? current->GetType() : WT_Unspecified;
    if (key==SDLK_ESCAPE) return false;
    auto cycle=[&](bool next) {
        if (next) host.SelectNextWidget();
        else host.SelectPrevWidget();
    };
    if (key==SDLK_F13 || key==SDLK_F14) {
        for (auto w:widgets) if (w->GetType()==WT_TabbedMenu) {
            host.SelectWidget(w);
            e.keysym.sym=key==SDLK_F13 ? SDLK_LEFT : SDLK_RIGHT;
            static_cast<CTabbedMenuWidget*>(w)->HandleKeyDown(e);
            host.RequestPaint();
            return true;
        }
        cycle(key==SDLK_F14);
        return true;
    }
    if (key==SDLK_F15 || key==SDLK_F16) {
        cycle(key==SDLK_F16);
        return true;
    }
    if (key==SDLK_RETURN) {
        extern bool nxFileKey(CEventHandlerWidget&,const SDL_KeyboardEvent&);
        if (nxFileKey(host,e)) return true;
        if (type==WT_ListBox) {
            if (screen==SCR_Demos && current->GetTagNo()==1004) {
                auto watch=host.GetWidget(1000); // TAG_WATCH, local recordings only
                if (watch && watch->IsActive()) {
                    host.OnClick(1000);
                    return true;
                }
            }
            CWidget* ok=host.GetWidget(TAG_OK,true);
            if ((host.GetType()==WT_Dialog || (host.GetType()==WT_Screen &&
                    static_cast<CScreen&>(host).GetScreenType()==SCR_HoldSelect && current->GetTagNo()==1100)) &&
                    ok && ok->IsActive() && ok->GetType()==WT_Button) {
                host.SelectWidget(ok);
                host.OnClick(TAG_OK);
            } else cycle(true);
            return true;
        }
        if (type==WT_TabbedMenu || type==WT_Slider) {
            cycle(true);
            return true;
        }
        return false;
    }
    const int dx=(key==SDLK_RIGHT)-(key==SDLK_LEFT);
    const int dy=(key==SDLK_DOWN)-(key==SDLK_UP);
    if (!dx && !dy) return false;
    if (!current) {
        host.SelectFirstWidget();
        return false;
    }
    if (type==WT_TabbedMenu && dy>0) {
        cycle(true);
        return true;
    }
    if (type==WT_Menu) {
        if (dx) key=dx>0 ? SDLK_DOWN : SDLK_UP;
        return false;
    }
    if ((type==WT_ListBox && dy && static_cast<CListBoxWidget*>(current)->GetItemCount()>1) || ((type==WT_Slider || type==WT_TabbedMenu) && dx)
            || type>=WT_Count || type==WT_Scrollable || type==WT_HTML) return false;

    const auto origin=nxRect(current);
    CWidget* best=nullptr;
    int64_t score=INT64_MAX;
    for (auto w:widgets) {
        if (w==current) continue;
        const auto candidate=origin.score(nxRect(w),dx,dy);
        if (candidate<score) {score=candidate; best=w;}
    }
    if (best) host.SelectWidget(best);
    else cycle(dx+dy>0);
    return true;
}

// Store geometry only. Modal dialogs can destroy their widgets before the next present.
#include "hints.inc"
#include "diagnostics.inc"
static FocusRect nxRing{};
static void nxUpdateFocus(CEventHandlerWidget* host) {
    nxRing={};
    nxContext=host ? (host->GetType()==WT_Screen ? int(static_cast<CScreen*>(host)->GetScreenType()) : -1) : 0;
    if (!host) return;
    if (nxContext==SCR_Browser) {
        auto browser=static_cast<CBrowserScreen*>(host);
        if (browser->HasManual()) {
            const auto r=browser->HelpFocus();
            nxRing={r.x,r.y,r.w,r.h};
            return;
        }
        nxContext=nxGuideContext;
    }
    if (host->GetType()==WT_Screen && static_cast<CScreen*>(host)->GetScreenType()==SCR_Game) return;
    if (auto map=nxWorldMap(*host)) {
        const auto r=map->nxMapRect();
        nxRing={r.x,r.y,r.w,r.h};
        return;
    }
    auto w=host->GetSelectedWidget();
    if (!w || !w->IsVisible(true) || w->GetType()==WT_Menu) return;
    nxRing=nxRect(w);
}

// PresentRect may already have shown a widget with the previous overlay.
// Mark one frame dirty when the overlay changes, even on a static screen.
bool nxFocus(CEventHandlerWidget* host) {
    if (pointerHost!=host) pointer.hide();
    static int x=-1,y=-1,drag=0;
    const int px=pointer.visible ? int(pointer.x) : -1,py=pointer.visible ? int(pointer.y) : -1;
    bool moved=x!=px || y!=py || drag!=pointer.drag;
    drag=pointer.drag;
    x=px; y=py;
    const auto old=nxRing;
    const int context=nxContext;
    nxUpdateFocus(host);
    if (nxDiagnostics) NxPerf::updateScene(host);
    return moved || context!=nxContext || old.x!=nxRing.x || old.y!=nxRing.y ||
        old.w!=nxRing.w || old.h!=nxRing.h;
}

void nxDrawFocus(SDL_Renderer* renderer,const SDL_Rect& view) {
    nxDrawHints(renderer,view);
    if (pointer.visible) {
        const int x=view.x+int(pointer.x)*view.w/1024,y=view.y+int(pointer.y)*view.h/768;
        Uint8 r,g,b,a;
        SDL_GetRenderDrawColor(renderer,&r,&g,&b,&a);
        if (pointer.drag) {
            const int ax=view.x+pointer.anchorX*view.w/1024,ay=view.y+pointer.anchorY*view.h/768;
            SDL_Rect area{std::min(ax,x),std::min(ay,y),std::abs(ax-x)+1,std::abs(ay-y)+1};
            SDL_SetRenderDrawColor(renderer,255,pointer.drag==SDL_BUTTON_LEFT ? 214 : 72,80,255);
            SDL_RenderDrawRect(renderer,&area);
        }
        for (int i=0;i<2;++i) {
            SDL_SetRenderDrawColor(renderer,i?255:24,i?214:17,i?80:8,255);
            SDL_Rect h{x-10,y-2+i,21,5-2*i},v{x-2+i,y-10,5-2*i,21};
            SDL_RenderFillRect(renderer,&h);
            SDL_RenderFillRect(renderer,&v);
        }
        SDL_SetRenderDrawColor(renderer,r,g,b,a);
        return;
    }
    if (!nxRing.w || !nxRing.h) return;
    const auto r=nxRing;
    SDL_Rect frame{view.x+r.x*view.w/1024-2,view.y+r.y*view.h/768-2,
                   r.w*view.w/1024+4,r.h*view.h/768+4};
    Uint8 red,green,blue,alpha;
    SDL_GetRenderDrawColor(renderer,&red,&green,&blue,&alpha);
    SDL_SetRenderDrawColor(renderer,52,29,9,255);
    SDL_RenderDrawRect(renderer,&frame);
    SDL_SetRenderDrawColor(renderer,255,190,43,255);
    for (int i=0;i<2;++i) {
        ++frame.x; ++frame.y; frame.w-=2; frame.h-=2;
        SDL_RenderDrawRect(renderer,&frame);
    }
    SDL_SetRenderDrawColor(renderer,red,green,blue,alpha);
}
