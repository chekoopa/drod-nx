#include "frame_stats.h"
#ifdef __SWITCH__
#include <malloc.h>
#endif
#include "DROD/GameScreen.h"
#include "DRODLib/CurrentGame.h"

bool nxDiagnostics=false;

namespace NxPerf {
    static FILE* logFile=nullptr;
    static bool show=false;
    static double msPerTick=0;
    static Uint64 start=0, previous=0;
    static NxFrameWindow logWindow, displayWindow;
    static int displayed=-1;
    enum Scene {Chooser,Title,Play,Cutscene,Map,Level,Settings,Dialog,Other,Transition};
    static Scene scene=Chooser;
    static unsigned hold=0,room=0;

    static void report() {
        const auto& w=logWindow;
        if (!logFile || !w.intervals) return;
        static const char* const names[]={"chooser","title","game","cutscene","world_map","level","settings","dialog","other","transition"};
        unsigned heapKiB=0;
#ifdef __SWITCH__
        heapKiB=unsigned(mallinfo().uordblks)/1024;
#endif
        fprintf(logFile,"%.0f,%s,%u,%u,%u,%.1f,%.2f,%.2f,%.2f,%.2f,%u,%u,%u\n",
            (previous-start)*msPerTick,names[scene],hold,room,w.intervals,w.fps(),
            w.elapsed/w.intervals,w.longest,w.renderTotal/w.intervals,w.renderMax,
            w.over50,w.over100,heapKiB);
        fflush(logFile);
        logWindow={};
    }

    static void updateScene(CEventHandlerWidget* host) {
        Scene next=host ? Dialog : Transition;
        unsigned h=0,r=0;
        if (host && host->GetType()==WT_Screen) {
            switch (static_cast<CScreen*>(host)->GetScreenType()) {
                case SCR_Title: next=Title; break;
                case SCR_Game: {
                    auto game=static_cast<CGameScreen*>(host)->GetCurrentGame();
                    next=game && game->IsCutScenePlaying() ? Cutscene : Play;
                    if (game && game->pHold) h=game->pHold->dwHoldID;
                    if (game && game->pRoom) r=game->pRoom->dwRoomID;
                    break;
                }
                case SCR_WorldMap: next=Map; break;
                case SCR_LevelStart: next=Level; break;
                case SCR_Settings: next=Settings; break;
                default: next=Other; break;
            }
        }
        if (scene==next && hold==h && room==r) return;
        report();
        scene=next; hold=h; room=r;
        previous=0;
        displayWindow={};
        displayed=-1;
    }
}

void nxStartDiagnostics() {
    using namespace NxPerf;
    auto on=[](const char* key) {
        std::string value;
        return CFiles::GetGameProfileString("Diagnostics",key,value) && value=="1";
    };
    if (!on("Enabled")) return;
    show=on("ShowFPS");
    if (on("WriteLog")) {
        const auto path=UnicodeToUTF8(CFiles::GetAppPath()+WS("/performance.log"));
        logFile=fopen(path.c_str(),"w");
        if (logFile) {
            fputs("time_ms,scene,hold,room,intervals,fps,frame_avg_ms,frame_max_ms,present_avg_ms,present_max_ms,over_50ms,over_100ms,heap_used_KiB\n",logFile);
            fflush(logFile);
        } else fprintf(stderr,"Cannot open performance.log\n");
    }
    if (!show && !logFile) return;
    scene=isClassic() ? Transition : Chooser;
    msPerTick=1000.0/SDL_GetPerformanceFrequency();
    start=SDL_GetPerformanceCounter();
    nxDiagnostics=true;
}

void nxEndChooser() {
    if (nxDiagnostics) NxPerf::updateScene(nullptr);
}

void nxStopDiagnostics() {
    nxDiagnostics=false;
    NxPerf::report();
    if (NxPerf::logFile) fclose(NxPerf::logFile);
    NxPerf::logFile=nullptr;
}

void nxResetFrameTiming() {
    NxPerf::previous=0;
}

void nxPresented(Uint64 begin) {
    using namespace NxPerf;
    const auto now=SDL_GetPerformanceCounter();
    if (previous) {
        const double gap=(now-previous)*msPerTick, render=(now-begin)*msPerTick;
        if (logFile) logWindow.add(gap,render);
        if (show) {
            displayWindow.add(gap,render);
            if (displayWindow.elapsed>=1000) {
                displayed=int(displayWindow.fps()+0.5);
                displayWindow={};
            }
        }
    }
    previous=now;
    if (logWindow.elapsed>=5000) report();
}

// Tiny 3x5 glyphs avoid a font load, texture churn or any extra presents.
void nxDrawFPS(SDL_Renderer* renderer,const SDL_Rect& view) {
    if (!NxPerf::show) return;
    static constexpr unsigned glyphs[]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        074644,075744,074717,000700
    };
    const int unit=std::max(2,view.h/180);
    const int x=std::max(0,(view.x-27*unit)/2), y=view.y+unit;
    SDL_Rect panel{x,y,27*unit,7*unit};
    Uint8 red,green,blue,alpha;
    SDL_GetRenderDrawColor(renderer,&red,&green,&blue,&alpha);
    SDL_SetRenderDrawColor(renderer,10,16,22,255);
    SDL_RenderFillRect(renderer,&panel);
    const int n=std::min(999,NxPerf::displayed);
    const int chars[]={n>=100?n/100:-1,n<0?13:n>=10?n/10%10:-1,n<0?13:n%10,10,11,12};
    SDL_Rect pixels[90];
    int count=0;
    for (int i=0;i<6;++i) {
        if (chars[i]<0) continue;
        for (int bit=0;bit<15;++bit)
            if (glyphs[chars[i]] & (1u<<(14-bit)))
                pixels[count++]={x+(1+i*4+(i>=3?2:0)+bit%3)*unit,y+(1+bit/3)*unit,unit,unit};
    }
    SDL_SetRenderDrawColor(renderer,255,215,124,255);
    SDL_RenderFillRects(renderer,pixels,count);
    SDL_SetRenderDrawColor(renderer,red,green,blue,alpha);
}
