    if (getenv("DROD_PROBE_HOLD")) {
        static Uint32 entered=SDL_GetTicks();
        if (SDL_GetTicks()-entered > 700) {
            fprintf(stderr,"hold=%u room=%u\n",pCurrentGame->pHold->dwHoldID,pCurrentGame->pRoom->dwRoomID);
            if (SDL_SaveBMP(GetDestSurface(),"probe.bmp") ||
                pCurrentGame->pHold->dwHoldID != UINT(atoi(getenv("DROD_PROBE_HOLD")))) std::_Exit(55);
            GoToScreen(SCR_None);
        }
        return;
    }
    extern void pollPad(bool,bool);
    extern bool laptopControls;
    pollPad(false,laptopControls);
    if (getenv("DROD_NAV_TEST")) {
        static bool sent=false;
        if (!sent) {
            SDL_Event escape={};
            escape.type=SDL_KEYDOWN;
            escape.key.keysym.sym=SDLK_ESCAPE;
            escape.key.keysym.scancode=SDL_SCANCODE_ESCAPE;
            SDL_PushEvent(&escape);
            sent=true;
        }
        return;
    }
    if (getenv("DROD_PAD_TEST")) {
        static SDL_Joystick* stick = SDL_JoystickOpen(SDL_JoystickAttachVirtual(
            SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0));
        if (!stick) std::_Exit(40);
        static Uint32 start = SDL_GetTicks();
        static UINT x = pCurrentGame->swordsman.wX, y = pCurrentGame->swordsman.wY;
        static UINT turn = pCurrentGame->wTurnNo;
        Uint32 dt = SDL_GetTicks()-start;
        if (dt > 1800) {
            fprintf(stderr, "pad (%u,%u)->(%u,%u) turns=%u\n", x, y,
                pCurrentGame->swordsman.wX, pCurrentGame->swordsman.wY, pCurrentGame->wTurnNo-turn);
            if (pCurrentGame->swordsman.wX!=x+1 || pCurrentGame->swordsman.wY!=y-1 ||
                pCurrentGame->wTurnNo!=turn+1) std::_Exit(41);
            SDL_JoystickClose(stick);
            GoToScreen(SCR_None);
        } else if (dt > 850) {
            SDL_JoystickSetVirtualAxis(stick, SDL_CONTROLLER_AXIS_LEFTX, 22000);
            SDL_JoystickSetVirtualAxis(stick, SDL_CONTROLLER_AXIS_LEFTY, -22000);
        }
        return;
    }
    if (getenv("DROD_CAPTURE")) {
        static Uint32 start = SDL_GetTicks();
        static int y = -1;
        Uint32 elapsed = SDL_GetTicks() - start;
        if (elapsed > 900 && y < 0) {
            if (getenv("DROD_RESUME")) {
                if (pCurrentGame->wTurnNo != 1 || pCurrentGame->swordsman.wY != 19) std::_Exit(33);
                fprintf(stderr, "resume ok\n");
                GoToScreen(SCR_None);
                return;
            }
            y = pCurrentGame->swordsman.wY;
            if (SDL_SaveBMP(GetDestSurface(), "frame.bmp")) std::_Exit(31);
            SDL_Event e = {};
            e.type = SDL_KEYDOWN;
            e.key.state = SDL_PRESSED;
            e.key.keysym.sym = SDLK_KP_8;
            e.key.keysym.scancode = SDL_SCANCODE_KP_8;
            SDL_PushEvent(&e);
            e.type = SDL_KEYUP;
            e.key.state = SDL_RELEASED;
            SDL_PushEvent(&e);
        } else if (elapsed > 1600) {
            int rc = SDL_SaveBMP(GetDestSurface(), "move.bmp");
            fprintf(stderr, "room=%u turn=%u y=%d->%u bmp=%d\n", pCurrentGame->pRoom->dwRoomID,
                    pCurrentGame->wTurnNo, y, pCurrentGame->swordsman.wY, rc);
            fflush(stderr);
            if (rc || pCurrentGame->wTurnNo!=1 || pCurrentGame->swordsman.wY+1!=UINT(y)) std::_Exit(32);
            GoToScreen(SCR_None);
            return;
        }
    }
