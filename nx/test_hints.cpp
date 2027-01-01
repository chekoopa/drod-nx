#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <memory>
#include <string>

// Minimal desktop adapters for the port's actual side-panel drawing code.
using WSTRING=std::string;
using WCHAR=char;
using UINT=unsigned;
using Font=std::unique_ptr<TTF_Font,decltype(&TTF_CloseFont)>;
#define WS(x) x
static WSTRING UTF8ToUnicode(const char* s) {return s;}
static std::string UnicodeToUTF8(const WSTRING& s) {return s;}
static std::string root;
namespace CFiles { static WSTRING GetResPath() {return root;} }
enum {SCR_Game=1,SCR_Settings,SCR_Demo,SCR_EditRoom,SCR_EditSelect,
      SCR_Browser,SCR_LevelStart,SCR_WinStart,SCR_WorldMap};
static SDL_Surface* checkedText(TTF_Font* font,const char* text,SDL_Color color) {
    auto wide=reinterpret_cast<Uint32*>(SDL_iconv_string("UTF-32LE","UTF-8",text,SDL_strlen(text)+1));
    assert(wide);
    for (auto p=wide;*p;++p) {
        if (*p>0xffff || !TTF_GlyphIsProvided(font,Uint16(*p))) {
            fprintf(stderr,"Missing U+%04X in %s\n",unsigned(*p),text);
            abort();
        }
    }
    SDL_free(wide);
    auto image=TTF_RenderUTF8_Blended(font,text,color);
    assert(image && image->w && image->h);
    return image;
}
#define TTF_RenderUTF8_Blended checkedText
#include "hints.inc"
#undef TTF_RenderUTF8_Blended
Movement nxMotion;
bool nxEnglish=false;

static void checkTutorials() {
    Font scroll(TTF_OpenFont((root+"/Fonts/times.ttf").c_str(),17),TTF_CloseFont);
    assert(scroll);
    const auto original=nxMotion;
    for (auto mode:{Movement::Single,Movement::Hybrid,Movement::Auto}) {
        nxMotion.mode=mode;
        for (const char* order:{"0123456","6543210"}) {
            assert(nxMotion.bind(order));
            for (UINT id:{10607,10608,10612,10618,10635,10636,10639,10640,10642,10643,
                          10649,10650,10654,10660,10678,10679,10681,10682,10683,10685}) {
                UINT length=0;
                const char* text=nxTutorial(id,&length);
                assert(text && length && length==SDL_strlen(text));
                auto rendered=checkedText(scroll.get(),text,{255,255,255,255});
                SDL_FreeSurface(rendered);
                auto wrapped=TTF_RenderUTF8_Blended_Wrapped(scroll.get(),text,{255,255,255,255},122);
                assert(wrapped && wrapped->h<=304);
                SDL_FreeSurface(wrapped);
                if (id==10639 || id==10681) assert(SDL_strstr(text,nxKey(Movement::Wait)));
                if (id==10643 || id==10682) assert(SDL_strstr(text,nxKey(Movement::Undo)));
            }
        }
    }
    nxMotion=original;
}

static int run(int cycles) {
    assert(!SDL_Init(SDL_INIT_VIDEO) && !TTF_Init());
    if (cycles && nxEnglish) checkTutorials();
    auto surface=SDL_CreateRGBSurfaceWithFormat(0,1280,720,32,SDL_PIXELFORMAT_RGB888);
    auto renderer=SDL_CreateSoftwareRenderer(surface);
    assert(renderer);
    const int initial=SDL_GetNumAllocations();
    int warm=0;
    for (int cycle=1;cycle<=cycles;++cycle) {
        nxMotion.swipe=(cycle%2)!=0;
        for (int screen:std::initializer_list<int>{SCR_Game,SCR_Settings,SCR_Demo,SCR_LevelStart,SCR_WinStart,
                SCR_EditRoom,SCR_EditSelect,SCR_Browser,nxGuideContext,SCR_WorldMap}) {
            nxContext=screen;
            SDL_FillRect(surface,nullptr,0);
            nxDrawHints(renderer,{160,0,960,720});
            SDL_RenderPresent(renderer);
            const auto pixels=static_cast<Uint32*>(surface->pixels);
            assert((pixels[0]&0xffffff)!=0);
            assert(((pixels[1279]&0xffffff)!=0)==(screen!=SCR_LevelStart && screen!=SCR_WinStart));
        }
        if (cycle==10) warm=SDL_GetNumAllocations();
        if (cycle>10) assert(SDL_GetNumAllocations()==warm);
    }
    if (cycles) printf("%d hint redraws, SDL allocations before %d, warm %d, final %d\n",
        cycles*10,initial,warm,SDL_GetNumAllocations());
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(surface);
    TTF_Quit();
    SDL_Quit();
    return SDL_GetNumAllocations();
}

int main(int argc,char** argv) {
    if (argc!=2 && argc!=3) return 1;
    root=argv[1];
    SDL_SetMainReady();
    SDL_setenv("SDL_VIDEODRIVER","dummy",1);
    const int control=run(0);
    const int stress=run(100);
    nxEnglish=true;
    if (argc==3) root=argv[2];
    assert(std::string(nxTutorial(10612,nullptr)).find("counterclockwise")!=std::string::npos);
    assert(run(100)==control);
    printf("After SDL shutdown: control %d, stress %d\n",control,stress);
    assert(control==stress);
}
