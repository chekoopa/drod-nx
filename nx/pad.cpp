#include <switch.h>
#include <SDL.h>
#include <cmath>
#include <atomic>
#include "input_gate.h"
#include "movement.h"
#include "touch.h"
#include "session_clock.h"
#include "session_audio.h"

static InputGate gate;
static bool ready=false;
static int cursorX,cursorY,cursorClick,cursorHeld;
bool nxPointerSample(int& x,int& y,int& click,int& held) {
    x=cursorX; y=cursorY; click=cursorClick; held=cursorHeld;
    return held>=0;
}
static AppletHookCookie hook;
#include "session.inc"

void nxStopSession() {
    if (running) appletUnhook(&hook);
    running=false;
}

static bool foreground() {
    if (interrupted.exchange(false)) {
        extern void nxCancelTouch();
        extern Movement nxMotion;
        nxCancelTouch();
        nxMotion.stop();
        ready=false;
        gate.reset(SDL_GetTicks());
    }
    return appletGetFocusState()==AppletFocusState_InFocus;
}

bool nxDocked() { return appletGetOperationMode()==AppletOperationMode_Console; }

bool nxReadPanel(unsigned& count,unsigned& id,int& x,int& y) {
    if (!foreground() || nxDocked()) return false;
    HidTouchScreenState state{};
    if (!hidGetTouchScreenStates(&state,1)) return false;
    const auto& t=state.touches[0];
    count=state.count;
    id=t.finger_id;
    x=t.x;
    y=t.y;
    return true;
}

bool laptopControls = false;
static PadState controller;
extern Movement nxMotion;
static Movement& movement=nxMotion;
void nxStopMovement(bool room) {
    if (!room || movement.stopAtRoom) movement.stop();
}
extern void readMovementSettings(Movement&);

void startPad() {
    hidInitializeTouchScreen();
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");
    readMovementSettings(movement);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&controller);
    appletHook(&hook,onAppletEvent,nullptr);
    running=true;
    appletSetFocusHandlingMode(AppletFocusHandlingMode_SuspendHomeSleepNotify);
}

static bool updatePad() {
    if (!foreground()) return false;
    padUpdate(&controller);
    const auto now=SDL_GetTicks();
    if (gate.changed(padGetStyleSet(&controller),padGetAttributes(&controller),now)) {
        movement.stop();
        nxPoint(nullptr);
        ready=false;
    }
    if (!gate.waiting && padIsConnected(&controller)) return true;
    const auto left=padGetStickPos(&controller,0);
    const auto right=padGetStickPos(&controller,1);
    return gate.accept(padIsConnected(&controller),padGetButtons(&controller),
        std::hypot(left.x,left.y),std::hypot(right.x,right.y),now);
}

static void tap(SDL_Keycode key, bool menu=false) {
    SDL_Event e{};
    e.type = SDL_KEYDOWN;
    e.key.state = SDL_PRESSED;
    if (menu) e.key.keysym.unused=0x4e585041;
    e.key.keysym.sym = key;
    e.key.keysym.scancode = SDL_GetScancodeFromKey(key);
    SDL_PushEvent(&e);
    e.type = SDL_KEYUP;
    e.key.state = SDL_RELEASED;
    SDL_PushEvent(&e);
}

void nxPollExitPad() {
    extern void nxExitHints();
    nxExitHints();
    movement.stop();
    if (!updatePad()) { SDL_Delay(1); return; }
    // The hold waits for key-up, the stairs for key-down. Send one full tap.
    // A held movement direction or ZR must not dismiss the statistics.
    if (padGetButtonsDown(&controller) & (HidNpadButton_A | HidNpadButton_B | HidNpadButton_Plus))
        tap(SDLK_RETURN);
    else
        SDL_Delay(1);
}

void pollPad(bool menu, bool laptop) {
    cursorX=cursorY=cursorClick=0;
    cursorHeld=-1;
    if (!updatePad()) return;
    const u64 held = padGetButtons(&controller);
    const u64 pressed = padGetButtonsDown(&controller);
    static constexpr u64 buttons[] = {HidNpadButton_A,HidNpadButton_X,HidNpadButton_Y,
        HidNpadButton_L,HidNpadButton_R,HidNpadButton_ZL,HidNpadButton_ZR};
    auto button=[](Movement::Action a){ return buttons[movement.buttons[a]]; };
    // Special commands use one tilt per return to centre, even across menus.
    const auto right=padGetStickPos(&controller,1);
    const double radius=std::hypot(right.x,right.y);
    if (radius<9000) ready=true;
    if (pressed & HidNpadButton_StickR) ready=false;
    if (menu) {
        cursorX=right.x;
        cursorY=right.y;
        cursorHeld=(held & HidNpadButton_ZR ? SDL_BUTTON_LMASK : 0) |
                   (held & HidNpadButton_ZL ? SDL_BUTTON_RMASK : 0);
        if (pressed & HidNpadButton_ZR) cursorClick=SDL_BUTTON_LEFT;
        else if (pressed & HidNpadButton_ZL) cursorClick=SDL_BUTTON_RIGHT;
    }
    if (ready && (std::abs(right.y)>23000 ||
            (std::abs(right.x)>23000 && std::abs(right.y)<12000))) {
        ready=false;
        if (!menu && !pressed) {
            movement.stop();
            if (std::abs(right.y)>23000) tap(right.y>0 ? SDLK_KP_PERIOD : SDLK_TAB);
            else tap(right.x>0 ? SDLK_F5 : SDLK_F6);
            return;
        }
    }
    if (menu) {
        if (pressed) SDL_ShowCursor(SDL_DISABLE);
        extern bool nxEditingRoom();
        // The key event reaches nxRoute on the next loop. Do not paint the
        // rectangle if ZR was released in the same HID report as copy/cut.
        if ((pressed & (HidNpadButton_X | HidNpadButton_Y)) && nxEditingRoom())
            cursorHeld |= SDL_BUTTON_LMASK;
        if ((pressed & HidNpadButton_Plus) && nxEditingRoom()) tap(SDLK_F20,true);
        else if (pressed & (HidNpadButton_B | HidNpadButton_Plus)) tap(SDLK_ESCAPE,true);
        else if (pressed & HidNpadButton_A) tap(SDLK_RETURN,true);
        else if (pressed & HidNpadButton_L) tap(SDLK_F13,true);
        else if (pressed & HidNpadButton_R) tap(SDLK_F14,true);
        else if (pressed & HidNpadButton_Y) tap(SDLK_F15,true);
        else if (pressed & HidNpadButton_X) tap(SDLK_F16,true);
        else if (pressed & HidNpadButton_Minus) tap(SDLK_F17,true);
        else if (pressed & HidNpadButton_StickL) tap(SDLK_F18,true);
        else if (pressed & HidNpadButton_StickR) tap(SDLK_F19,true);
    } else {
        if (pressed & (HidNpadButton_B | HidNpadButton_Plus)) tap(SDLK_ESCAPE);
        if (pressed & HidNpadButton_Minus) tap(SDLK_RETURN);
        if (pressed & HidNpadButton_StickL) tap(laptop ? SDLK_0 : SDLK_KP_PLUS);
        if (pressed & HidNpadButton_StickR) tap(SDLK_SPACE);
        if (pressed & button(Movement::Wait)) tap(laptop ? SDLK_i : SDLK_KP_5);
        if (pressed & button(Movement::Right)) tap(SDLK_w);
        if (pressed & button(Movement::Left)) tap(SDLK_q);
        if (pressed & button(Movement::Undo)) tap(SDLK_BACKSPACE);
        if (pressed & button(Movement::Restart)) tap(SDLK_r);
    }
    int x = int(bool(held & HidNpadButton_Right)) - int(bool(held & HidNpadButton_Left));
    int y = int(bool(held & HidNpadButton_Down)) - int(bool(held & HidNpadButton_Up));
    const auto stick = padGetStickPos(&controller, 0);
    const double r = std::hypot(stick.x, stick.y);
    const bool neutral = !x && !y && r < 9000;
    if (!x && !y && r > movement.threshold()) {
        if (std::abs(stick.x) > r*movement.axisRatio()) x = stick.x > 0 ? 1 : -1;
        if (std::abs(stick.y) > r*movement.axisRatio()) y = stick.y > 0 ? -1 : 1;
    }
    u64 actions = HidNpadButton_B | HidNpadButton_Plus;
    for (unsigned i=0;i<Movement::Step;++i)
        actions |= menu ? buttons[i] : buttons[movement.buttons[i]];
    if (!menu) actions |= HidNpadButton_Minus | HidNpadButton_StickL | HidNpadButton_StickR;
    if (!movement.step(nxGameTicks(), menu, neutral, x || y,
                       held & button(Movement::Repeat), pressed & button(Movement::Step),
                       pressed & actions)) return;
    if (menu) {
        SDL_ShowCursor(SDL_DISABLE);
        tap(y ? (y < 0 ? SDLK_UP : SDLK_DOWN) : (x < 0 ? SDLK_LEFT : SDLK_RIGHT),true);
        return;
    }
    extern SDL_Keycode nxStepKey(bool,int);
    tap(nxStepKey(laptop,(y+1)*3+x+1));
}

SDL_Keycode nxStepKey(bool laptop,int direction) {
    static constexpr SDL_Keycode keys[2][9] = {
        {SDLK_KP_7,SDLK_KP_8,SDLK_KP_9,SDLK_KP_4,SDLK_KP_5,SDLK_KP_6,SDLK_KP_1,SDLK_KP_2,SDLK_KP_3},
        {SDLK_7,SDLK_8,SDLK_9,SDLK_u,SDLK_i,SDLK_o,SDLK_j,SDLK_k,SDLK_l}
    };
    return keys[laptop][direction];
}
