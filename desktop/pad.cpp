#include <SDL.h>
#include <cmath>

namespace {
SDL_GameController* pad = nullptr;
bool armed = false;
Uint32 nextScan = 0;
Uint32 previous = 0;

void tap(SDL_Keycode key) {
    SDL_Event event = {};
    event.type = SDL_KEYDOWN;
    event.key.state = SDL_PRESSED;
    event.key.keysym.sym = key;
    event.key.keysym.scancode = SDL_GetScancodeFromKey(key);
    SDL_PushEvent(&event);
    event.type = SDL_KEYUP;
    event.key.state = SDL_RELEASED;
    SDL_PushEvent(&event);
}
}

void closePad() {
    if (pad) SDL_GameControllerClose(pad);
    pad = nullptr;
    previous = 0;
    armed = false;
}

// Poll during gameplay only. One step per excursion from the neutral zone.
void pollPad(bool menu, bool laptop) {
    if (!SDL_WasInit(SDL_INIT_GAMECONTROLLER)) return;
    if (pad && !SDL_GameControllerGetAttached(pad)) closePad();
    const Uint32 now = SDL_GetTicks();
    if (!pad) {
        if (nextScan && Sint32(now-nextScan)<0) return;
        nextScan = now + 500;
        for (int i=0; !pad && i<SDL_NumJoysticks(); ++i)
            if (SDL_IsGameController(i)) pad = SDL_GameControllerOpen(i);
        if (!pad) return;
    }
    auto down = [](SDL_GameControllerButton button) {
        return int(SDL_GameControllerGetButton(pad, button));
    };
    int x = down(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) - down(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
    int y = down(SDL_CONTROLLER_BUTTON_DPAD_DOWN) - down(SDL_CONTROLLER_BUTTON_DPAD_UP);
    const int ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
    const int ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
    const double radius = std::hypot(ax, ay);
    if (!x && !y && radius < 9000) armed = true;
    if (!x && !y && radius > 17500) {
        x = std::abs(ax) > radius*0.382683 ? (ax>0 ? 1 : -1) : 0;
        y = std::abs(ay) > radius*0.382683 ? (ay>0 ? 1 : -1) : 0;
    }
    if (armed && (x || y)) {
        const SDL_Keycode directions[3][3] = {
            {SDLK_KP_7, SDLK_KP_8, SDLK_KP_9},
            {SDLK_KP_4, SDLK_KP_5, SDLK_KP_6},
            {SDLK_KP_1, SDLK_KP_2, SDLK_KP_3}
        };
        const SDL_Keycode notebook[3][3] = {
            {SDLK_7,SDLK_8,SDLK_9}, {SDLK_u,SDLK_i,SDLK_o}, {SDLK_j,SDLK_k,SDLK_l}
        };
        if (!menu) tap(laptop ? notebook[y+1][x+1] : directions[y+1][x+1]);
        else tap(y ? (y<0?SDLK_UP:SDLK_DOWN) : (x<0?SDLK_LEFT:SDLK_RIGHT));
        armed = false;
    }
    const struct { SDL_GameControllerButton button; SDL_Keycode key; } bindings[] = {
        {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDLK_q},
        {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDLK_w},
        {SDL_CONTROLLER_BUTTON_A, laptop?SDLK_i:SDLK_KP_5},
        {SDL_CONTROLLER_BUTTON_X, SDLK_BACKSPACE},
        {SDL_CONTROLLER_BUTTON_START, SDLK_ESCAPE}
    };
    Uint32 buttons = 0;
    for (auto binding : bindings) {
        const Uint32 bit = 1u << binding.button;
        if (!down(binding.button)) continue;
        buttons |= bit;
        if (!(previous & bit)) {
            if (!menu) tap(binding.key);
            else if(binding.button==SDL_CONTROLLER_BUTTON_A) tap(SDLK_RETURN);
        }
    }
    previous = buttons;
}
bool laptopControls = false;
