static bool initialTitle = true;
if (initialTitle && eNextScreen == SCR_Title) {
    initialTitle = false;
    extern bool isClassic();
    extern int chooseCampaign(bool&);
    const bool direct = getenv("DROD_CAPTURE") || getenv("DROD_NAV_TEST") || getenv("DROD_PROBE_HOLD");
    if (getenv("DROD_SETTINGS_TEST")) {
        g_pTheSM->InsertReturnScreen(SCR_Title);
        eNextScreen = SCR_Settings;
    } else if (direct) {
        g_pTheSM->InsertReturnScreen(SCR_Title);
        const UINT hold = getenv("DROD_PROBE_HOLD") ? atoi(getenv("DROD_PROBE_HOLD")) : 10001;
        if (!g_pTheDB->Holds.Exists(hold)) return 26;
        g_pTheDB->SetHoldID(hold);
        auto game = static_cast<CGameScreen*>(g_pTheSM->GetScreen(SCR_Game));
        if (!g_pTheDBM->LoadGeneralTileImages()) return 27;
        if ((!game->LoadContinueGame()) && !game->LoadNewGame(hold)) return 25;
        eNextScreen = SCR_Game;
    } else if (!isClassic() && g_pTheDB->Holds.Exists(1)) {
        bool menuOnly=false;
        const int choice = chooseCampaign(menuOnly);
        if (!choice) break;
        extern SCREENTYPE openCampaign(UINT,bool);
        eNextScreen=openCampaign(choice,menuOnly);
    }
}
eNextScreen = (SCREENTYPE)g_pTheSM->ActivateScreen(eNextScreen);
