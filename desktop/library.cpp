#include "DRODLib/SettingsKeys.h"
#include "DRODLib/Db.h"
#include "FrontEndLib/Screen.h"
#include "BackEndLib/Files.h"
#include <SDL_ttf.h>
#include <memory>
#include <vector>
#include <climits>
#include <cstdlib>
#include "DROD/DrodBitmapManager.h"
#include "DROD/DrodScreenManager.h"
#include "DROD/GameScreen.h"

bool isClassic() {
    static const bool classic = CFiles::DoesFileExist((CFiles::GetResPath()+L"\\classic.flag").c_str());
    return classic;
}

namespace {

using Font = std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)>;
struct Canvas {
    SDL_Surface* screen;
    void box(int x,int y,int w,int h,Uint32 color) {
        SDL_Rect rect{x,y,w,h};
        SDL_FillRect(screen,&rect,SDL_MapRGB(screen->format,color>>16,color>>8,color));
    }
    void label(const Font& font,const char* text,int x,int y,SDL_Color color) {
        auto s=TTF_RenderUTF8_Blended(font.get(),text,color);
        if (!s) return;
        SDL_Rect pos{x-s->w/2,y-s->h/2,s->w,s->h};
        SDL_BlitSurface(s,nullptr,screen,&pos);
        SDL_FreeSurface(s);
    }
};
}

// The two-card picker used a single LastGame before 0.9.10.
// Fall back to the legacy key until this player has selected a campaign.
static std::string campaignKey(UINT player) {
    return "LastGame_" + std::to_string(player);
}

static bool customCampaign(UINT id) {
    return id>10004 && g_pTheDB->Holds.GetStatus(id)==CDbHold::Homemade;
}

UINT lastCustomCampaign(UINT player) {
    std::string value;
    if (isClassic() || !player || !CFiles::GetGameProfileString(INISection::Startup,
            ("LastCustom_"+std::to_string(player)).c_str(),value) ||
            value.empty() || value.size()>10 || value.find_first_not_of("0123456789")!=std::string::npos)
        return 0;
    const auto id=std::strtoull(value.c_str(),nullptr,10);
    return id<=INT_MAX && customCampaign(UINT(id)) ? UINT(id) : 0;
}

UINT playerCampaign(UINT player) {
    if (isClassic()) return 0;
    std::string last;
    if (!CFiles::GetGameProfileString(INISection::Startup,campaignKey(player).c_str(),last))
        return 0;
    if (last=="Custom") return lastCustomCampaign(player);
    if (last=="KDD") return 10001;
    if (last=="TSS" && g_pTheDB->Holds.Exists(1)) return 1;
    if (last=="Choice" && g_pTheDB->Holds.Exists(10004)) return 10004;
    return 0;
}

void rememberCampaign(UINT player,UINT hold) {
    if (isClassic() || !player) return;
    const bool custom=customCampaign(hold);
    if (!custom && hold!=1 && hold!=10001 && hold!=10004) return;
    if (custom && lastCustomCampaign(player)!=hold)
        CFiles().WriteGameProfileString(INISection::Startup,
            ("LastCustom_"+std::to_string(player)).c_str(),std::to_string(hold).c_str());
    if (playerCampaign(player)!=hold)
        CFiles().WriteGameProfileString(INISection::Startup,campaignKey(player).c_str(),
            custom ? "Custom" : hold==1 ? "TSS" : hold==10004 ? "Choice" : "KDD");
}

// A broken or missing continue slot must never silently start a new game.
SCREENTYPE openCampaign(UINT hold,bool menuOnly) {
    auto& db=*g_pTheDB;
    db.SetHoldID(hold);
    if (menuOnly || !customCampaign(hold) || !db.SavedGames.FindByContinue(hold)) return SCR_Title;
    auto* game=static_cast<CGameScreen*>(g_pTheSM->GetScreen(SCR_Game));
    if (!game || !g_pTheDBM->LoadGeneralTileImages() || !game->LoadContinueGame())
        return SCR_Title;
    rememberCampaign(db.GetPlayerID(),hold);
    g_pTheSM->InsertReturnScreen(SCR_Title);
    return game->SelectGotoScreen();
}

static int campaignAt(int x,int y,bool custom) {
    if (custom && x>=50 && x<974 && y>=596 && y<682) return 2;
    if (y<216 || y>=576) return -1;
    return x>=50 && x<500 ? 0 : x>=524 && x<974 ? 1 : -1;
}

static std::string fitLabel(const Font& font,std::string text,int maxWidth) {
    const auto original=text.size();
    if (original>512) {
        size_t end=512;
        while (end && (static_cast<unsigned char>(text[end])&0xc0)==0x80) --end;
        text.resize(end);
    }
    while (!text.empty()) {
        const auto label=text.size()==original ? text : text+"…";
        int width=0;
        if (!TTF_SizeUTF8(font.get(),label.c_str(),&width,nullptr) && width<=maxWidth)
            return label;
        auto end=text.size()-1;
        while (end && (static_cast<unsigned char>(text[end])&0xc0)==0x80) --end;
        text.resize(end);
    }
    return "…";
}

int chooseCampaign(bool& menuOnly) {
    menuOnly=false;
    auto& db=*g_pTheDB;
    const UINT original=db.GetPlayerID();
    std::vector<UINT> players;
    size_t index=0;
    {
        CDb local;
        local.Players.FilterByLocal();
        const auto ids=local.Players.GetIDs();
        for (auto id:ids) {
            if (id==original) index=players.size();
            players.push_back(id);
        }
    }
    if (players.empty() || players[index]!=original) return 0;
    const bool multiple=players.size()>1;
    const bool nxEnglish=Language::GetLanguage()==Language::English;
    const char* names[] = {(nxEnglish ? "King Dugan's Dungeon" : "Подземелье короля Дугана"), (nxEnglish ? "The Second Sky" : "Второе небо")};
    const char* originals[] = {"King Dugan’s Dungeon", "The Second Sky"};
    const std::string path=UnicodeToUTF8(CFiles::GetResPath()+L"\\Fonts\\times.ttf");
    Font title(TTF_OpenFont(path.c_str(),45),TTF_CloseFont);
    Font item(TTF_OpenFont(path.c_str(),30),TTF_CloseFont);
    Font small(TTF_OpenFont(path.c_str(),22),TTF_CloseFont);
    if (!title || !item || !small) return 0;
    TTF_SetFontStyle(title.get(),TTF_STYLE_BOLD);
    Canvas c{GetWindowShadowSurface(GetMainWindow())};
    using Image = std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)>;
    auto load=[](const WCHAR* name){return Image(g_pTheDBM->LoadImageSurface(name),SDL_FreeSurface);};
    Image backgrounds[]={load(L"TitleBG_KDD"),load(L"TitleTSS_BG1")};
    Image logos[]={load(L"TitleLogo_KDD"),load(L"TitleLogo_TSS")};
    const SDL_Color ivory{252,240,207,255}, gold{241,192,103,255}, grey{174,196,192,255};
    CScreen::SetCursor();
    SDL_ShowCursor(SDL_ENABLE);
    std::string caption,playerName;
    UINT custom=0;
    int selected=0,mainCard=0;
    bool resume=false;
    bool repaint=true;
    auto preview=[&](size_t next) {
        const UINT player=players[next];
        std::unique_ptr<CDbPlayer> profile(db.Players.GetByID(player));
        if (!profile) return;
        index=next;
        const auto name=UnicodeToUTF8((WSTRING)profile->NameText);
        playerName=fitLabel(small,multiple ? name : (nxEnglish ? "Player - " : "Игрок — ")+name,multiple?460:880);
        custom=lastCustomCampaign(player);
        // FindByContinue filters by active player. Restore it before pumping
        // events so cancelling or suspending never persists a preview.
        db.SetPlayerID(player,false);
        resume=custom && db.SavedGames.FindByContinue(custom);
        db.SetPlayerID(original,false);
        if (custom) {
            caption=UnicodeToUTF8(db.Holds.GetHoldName(custom));
            if (caption.empty()) caption=(nxEnglish ? "Custom hold" : "Пользовательская кампания");
            caption=fitLabel(item,caption,resume?520:644);
        }
        std::string last;
        const UINT preferred=playerCampaign(player);
        mainCard=preferred ? preferred==1 :
            CFiles::GetGameProfileString(INISection::Startup,"LastGame",last) && last=="TSS";
        selected=custom && preferred==custom ? 2 : mainCard;
        repaint=true;
    };
    preview(index);
    auto tapPlayer=[&](int x,int y) {
        if (!multiple || x<50 || x>=974 || y<143 || y>=201) return false;
        preview((index+(x<246 ? players.size()-1 : 1))%players.size());
        return true;
    };
    auto confirm=[&](bool menu=false){
        const UINT player=players[index];
        if (player!=original) {
            auto* game=static_cast<CGameScreen*>(g_pTheSM->GetScreen(SCR_Game));
            if (!game) return 0;
            db.SetPlayerID(player,false);
            game->EnablePlayerSettings(player);
        }
        menuOnly=menu && selected==2 && resume;
        return selected==2 ? int(custom) : selected==1 ? 1 : 10001;
    };
    for (;;) {
        if(repaint) {
            c.box(0,0,1024,768,0x101c22);
            c.label(small,"D R O D",512,55,gold);
            c.label(title,(nxEnglish ? "Choose a game" : "Выберите игру"),512,109,ivory);
            if (multiple) {
                c.box(50,143,924,58,0x1a3037);
                const auto count=std::to_string(index+1)+" / "+std::to_string(players.size());
                c.label(small,("‹   "+count).c_str(),148,172,gold);
                c.label(small,playerName.c_str(),512,172,ivory);
                c.label(small,(nxEnglish ? "Y   Player   >" : "Y   Игрок   ›"),876,172,gold);
            } else if (!playerName.empty()) c.label(small,playerName.c_str(),512,170,grey);
            for(int i=0;i<2;++i) {
                const int x=50+474*i;
                const bool on=i==selected;
                c.box(x,216,450,360,on?0xe6b55e:0x526265);
                c.box(x+3,219,444,354,on?0x29424a:0x1a3037);
                SDL_Rect dst{x+3,219,444,243};
                auto bg=backgrounds[i].get(),logo=logos[i].get();
                if(bg) {
                    const int h=bg->w*dst.h/dst.w;
                    SDL_Rect src{0,(bg->h-h)/2,bg->w,h};
                    SDL_BlitScaled(bg,&src,c.screen,&dst);
                }
                if(logo) {
                    const int h=366*logo->h/logo->w;
                    SDL_Rect rect{x+42,340-h/2,366,h};
                    SDL_BlitScaled(logo,nullptr,c.screen,&rect);
                }
                c.label(item,names[i],x+225,501,on?gold:ivory);
                c.label(small,nxEnglish ? (i ? "TSS" : "KDD") : originals[i],x+225,541,grey);
            }
            if (custom) {
                const bool on=selected==2;
                c.box(50,596,924,86,on?0xe6b55e:0x526265);
                c.box(53,599,918,80,on?0x29424a:0x1a3037);
                c.label(small,resume?(nxEnglish ? "Continue" : "Продолжить"):(nxEnglish ? "Open menu" : "Открыть меню"),155,639,on?gold:grey);
                c.box(260,614,2,50,on?0xe6b55e:0x526265);
                c.label(item,caption.c_str(),resume?535:617,639,ivory);
                if (resume) {
                    c.box(810,614,2,50,on?0xe6b55e:0x526265);
                    c.label(small,(nxEnglish ? "X   Menu" : "X   Меню"),892,639,gold);
                }
            }
#if defined(__SWITCH__) || defined(DROD_AUDIT_CHOOSER)
            c.label(small,custom ? (nxEnglish ? "Stick    Select          L / R    Main games          A    Choose          B    Exit" : "Стик    Выбор          L / R    Основные игры          A    Выбрать          B    Выход") :
                (nxEnglish ? "Stick or L / R    Select          A    Open menu          B    Exit" : "Стик или L / R    Выбор          A    Открыть меню          B    Выход"),512,custom?723:638,ivory);
            if (!custom) c.label(small,(nxEnglish ? "Open the game menu to switch holds or continue a saved game." : "В меню игры можно сменить кампанию и продолжить сохранённую партию."),512,692,grey);
#else
            c.label(small,(nxEnglish ? "Arrows   Select        Enter   Open        Esc   Exit" : "Стрелки   Выбор        Enter   Открыть        Esc   Выход"),512,custom?723:677,grey);
#endif
            PresentRect(c.screen);
            PresentFrame();
            if (const char* test=getenv("DROD_MENU_TEST"); test && *test) {
                if (SDL_SaveBMP(c.screen,"choose.bmp")) std::_Exit(53);
                if (atoi(test)) selected = atoi(test)==3 && custom ? 2 : atoi(test)==2;
                return confirm();
            }
            repaint=false;
        }
        extern void pollPad(bool,bool);
        pollPad(true,false);
        SDL_Event e;
        if(!SDL_WaitEventTimeout(&e,30)) continue;
        if(e.type==SDL_QUIT) return 0;
        if(e.type==SDL_WINDOWEVENT) {
            if(e.window.event==SDL_WINDOWEVENT_CLOSE) return 0;
            if(e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED) UpdateWindowSize(e.window.data1,e.window.data2);
            repaint=true;
        }
        if(e.type==SDL_MOUSEMOTION || e.type==SDL_MOUSEBUTTONDOWN) {
            const bool click=e.type==SDL_MOUSEBUTTONDOWN;
            int x=click?e.button.x:e.motion.x, y=click?e.button.y:e.motion.y;
            ConvertPhysicalCoordsToLogical(&x,&y);
            if (click && e.button.button==SDL_BUTTON_LEFT && tapPlayer(x,y)) continue;
            const int i=campaignAt(x,y,custom!=0);
            if(i>=0) {
                if (i<2) mainCard=i;
                repaint=selected!=i || repaint;
                selected=i;
                if(click && e.button.button==SDL_BUTTON_LEFT) return confirm(x>=810);
            }
        }
        if(e.type==SDL_KEYDOWN) {
            switch(e.key.keysym.sym) {
                case SDLK_ESCAPE: return 0;
                case SDLK_F15: case SDLK_y:
                    if (multiple && !e.key.repeat) preview((index+1)%players.size());
                    break;
                case SDLK_F16: case SDLK_x:
                    if (resume) { selected=2; return confirm(true); }
                    break;
                case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: return confirm();
                case SDLK_F13: case SDLK_LEFT: case SDLK_KP_4: selected=mainCard=0; break;
                case SDLK_F14: case SDLK_RIGHT: case SDLK_KP_6: selected=mainCard=1; break;
                case SDLK_UP: case SDLK_DOWN:
                    if (custom) selected=selected==2 ? mainCard : 2;
                    else selected=mainCard=1-selected;
                    break;
            }
            repaint=true;
        }
    }
}
