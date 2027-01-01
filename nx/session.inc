static std::atomic<bool> interrupted{false};
static std::atomic<bool> systemEvent{false};
static std::atomic<bool> displayEvent{false};
static SessionClock session;
static SessionAudio audio;
static bool running=false,servicing=false;
static unsigned wakeSerial=0;
class CEventHandlerWidget;
extern void nxPoint(CEventHandlerWidget*);

void nxInterruptInput() { interrupted.store(true); }

static void onAppletEvent(AppletHookType event,void*) {
    if (event==AppletHookType_OnOperationMode) {
        displayEvent.store(true);
        nxInterruptInput();
    }
    if (event==AppletHookType_OnFocusState || event==AppletHookType_OnResume) {
        systemEvent.store(true);
        nxInterruptInput();
    }
}

static bool staleInput(Uint32 type) {
    return (type>=SDL_KEYDOWN && type<=SDL_KEYMAPCHANGED) ||
           (type>=SDL_MOUSEMOTION && type<=SDL_MOUSEWHEEL) ||
           (type>=SDL_FINGERDOWN && type<=SDL_FINGERMOTION);
}

// Only the main thread services the mixer and SDL. SWITCH_PumpEvents
// already calls appletMainLoop, including forwarding exit requests.
unsigned nxServiceSession(bool pump) {
    if (!running || servicing) return wakeSerial;
    servicing=true;
    if (pump) SDL_PumpEvents();
    const bool paused=systemEvent.exchange(false) || appletGetFocusState()!=AppletFocusState_InFocus;
    if (paused) {
        session.sample(SDL_GetTicks(),true);
        audio.pause();
        while (appletGetFocusState()!=AppletFocusState_InFocus && !SDL_HasEvent(SDL_QUIT)) {
            SDL_Delay(16);
            SDL_PumpEvents();
        }
        systemEvent.exchange(false);
    }
    const bool resized=displayEvent.exchange(false);
    if (paused || resized) {
        SDL_FilterEvents([](void*,SDL_Event* e)->int {return !staleInput(e->type);},nullptr);
        nxInterruptInput();
        nxPoint(nullptr);
        if (paused) {
            audio.resume();
            session.sample(SDL_GetTicks());
        }
        extern void nxResetFrameTiming();
        nxResetFrameTiming();
        ++wakeSerial;
    }
    servicing=false;
    return wakeSerial;
}

unsigned nxGameTicks() {
    if (servicing) return session.elapsed;
    const auto now=SDL_GetTicks();
    // A render call or OS suspension can block between two event polls.
    // Check Horizon before counting a long gap, including in transition loops.
    if (running && (systemEvent.load() || now-session.last>=250)) {
        nxServiceSession(true);
        return session.sample(SDL_GetTicks());
    }
    return session.sample(now);
}

bool nxDiscardInterruptedInput(Uint32 type) {
    if (type==SDL_QUIT) return false;
    const auto previous=wakeSerial;
    return nxServiceSession(false)!=previous && staleInput(type);
}
