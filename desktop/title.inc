    extern void pollPad(bool,bool);
    pollPad(true,false);
    if (getenv("DROD_NAV_TEST"))
        std::_Exit(SDL_SaveBMP(GetDestSurface(),"return.bmp") ? 53 : 0);
    if (getenv("DROD_HOLDS_TEST")) {
        static int step = 0;
        SDL_Event event = {};
        event.type = SDL_KEYDOWN;
        event.key.state = SDL_PRESSED;
        switch (++step) {
            case 1: event.key.keysym.sym = SDLK_DOWN; break;
            case 2:
                if (this->pMenu->GetOnOption() != MNU_PLAYMENU) std::_Exit(58);
                event.key.keysym.sym = SDLK_RETURN;
                break;
            case 3:
                if (!this->pPlayMenu->IsVisible()) std::_Exit(59);
                GoToScreen(ProcessMenuSelection(MNU_WHERE));
                return;
            default: return;
        }
        event.key.keysym.scancode = SDL_GetScancodeFromKey(event.key.keysym.sym);
        SDL_PushEvent(&event);
        event.type = SDL_KEYUP;
        SDL_PushEvent(&event);
        return;
    }
    if (getenv("DROD_MENU_TEST")) {
        if (SDL_SaveBMP(GetDestSurface(),"menu.bmp")) std::_Exit(53);
        ProcessMenuSelection(MNU_PLAYMENU);
        Paint();
        if (SDL_SaveBMP(GetDestSurface(),"play.bmp")) std::_Exit(54);
        if (const char* expected = getenv("DROD_TUTORIAL_TEST")) {
            const UINT hold = atoi(expected);
            CFiles().WriteGameProfileString(INISection::Localization, INIKey::Keyboard, hold%2 ? "1" : "0");
            const auto next = ProcessMenuSelection(MNU_TUTORIAL);
            if (next == SCR_Title || g_pTheDB->GetHoldID() != hold) std::_Exit(56);
            if ((hold == 10002 || hold == 10003) && next != SCR_LevelStart) std::_Exit(61);
        }
        std::_Exit(0);
    }
