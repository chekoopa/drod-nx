from pathlib import Path
import shutil
import sys
here = Path(__file__).resolve().parent

def edit(file, old, new):
    path = Path(file)
    raw = path.read_bytes()
    old, new = old.encode(), new.encode()
    if old.startswith(b"GetWString(this->style") and b"Numeric styles" in raw:
        return
    if new and new in raw:
        return

    if old not in raw:
        raise RuntimeError(f"Unexpected source in {file}: {old}")
    path.write_bytes(raw.replace(old, new, 1))

def replace_all(file, old, new):
    path = Path(file)
    raw = path.read_bytes()
    if old.encode() not in raw and new.encode() not in raw:
        raise RuntimeError(f"Unexpected source in {file}: {old}")
    if old.encode() in raw:
        path.write_bytes(raw.replace(old.encode(), new.encode()))

for filename in ("offline.cpp", "CMakeLists.txt", "start.inc", "capture.inc", "pad.cpp"):
    shutil.copyfile(here / filename, filename)

# CDbPlayer exports original names in the default language. Use the same
# language when matching the author of an imported campaign reference.
edit("DRODLib/DbPlayers.cpp", "if (FromDbOriginalNameText == this->OriginalNameText)",
     "FromDbOriginalNameText.UseDefaultLanguage();\n            if (FromDbOriginalNameText == this->OriginalNameText)")
# File search handles are pointer-sized on 64-bit Windows.
replace_all("BackEndLib/Files.cpp","long hFile;", "intptr_t hFile;")
edit("BackEndLib/PortsBase.h", "#  define USE_CXX11 1", "// MinGW uses Windows WCHAR")
edit("BackEndLib/Types.h", "static inline long long atoll (const char* str) { return _atoi64(str); }", "// MinGW provides atoll")
edit("BackEndLib/Files.cpp", "\tSetupHomePath();", """
    CFiles::wszDatPath = CFiles::wszAppPath + L"\\\\profile";
    CFiles::wszResPath = CFiles::wszAppPath + L"\\\\Data";
    InitINI();
    return;
""")
key = "GetWString(this->style, StyleNameBytes);"
edit("DRODLib/DbRooms.cpp", key, key + "\n" + (here.parent / "compat/style.inc").read_text()
     + "\n" + (here.parent / "compat/import_style.inc").read_text())
# Keep all legacy columns, including numeric Style and nested room records.
# Metakit drops properties absent from the stored definition on commit.
key = "m_pHoldStorage = new c4_Storage(filename.c_str(), 1);"
edit("DRODLib/DbBase.cpp",key,key+"""
        if (const char* description=m_pHoldStorage->Description("Rooms")) {
            const string columns(description);
            if (columns.find("Style:I")!=string::npos && columns.find("StyleName:B")==string::npos)
                m_pHoldStorage->GetAs(("Rooms["+columns+",StyleName:B]").c_str());
        }""")
edit("DROD/Main.cpp", "eNextScreen = SCR_NewPlayer;", '#include "../start.inc"')
edit("DROD/Main.cpp", "MESSAGE_ID ret = Init(bNoFullscreen, bNoSound);",
     'MESSAGE_ID ret = Init(true, true);\n    if (!ret) SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); if (ret) fprintf(stderr, "init=%d %s\\n", int(ret), SDL_GetError()); fflush(stderr);')
edit("DROD/GameScreen.cpp", "\tUploadDemoPolling();", '#include "../capture.inc"\n\tUploadDemoPolling();')
edit("DROD/DrodFontManager.cpp", '#ifdef RUSSIAN_BUILD', '#if 1 // supplied Russian fonts')

edit("DROD/Main.cpp", "SDL_GetWindowWMInfo(window.get(), &Info);", "if (SDL_GetWindowWMInfo(window.get(), &Info)) {")
edit("DROD/Main.cpp", "return static_cast<MESSAGE_ID>(-1);", "return static_cast<MESSAGE_ID>(-1);\n        }")
edit("DROD/Main.cpp", "Language::SetLanguage(CDrodBitmapManager::GetLanguage());", "Language::SetLanguage(Language::Russian);")
edit("DROD/GameScreen.cpp", "#ifdef RUSSIAN_BUILD", "#if 1 // Two rows for Russian labels")
edit("DROD/RestoreScreen.cpp", "#ifdef RUSSIAN_BUILD", "#if 1 // Wider buttons for Russian labels")
edit("DROD/SelectPlayerScreen.cpp", "#ifdef RUSSIAN_BUILD\n\tstatic const int X_EXPORTBUTTON = 65;",
     "#if 1 // Russian save export label\n\tstatic const int X_EXPORTBUTTON = 65;")
edit("DROD/RestoreScreen.cpp", "CX_FURTHEST_SAVE = 140;", "CX_FURTHEST_SAVE = 165;")
edit("DROD/DrodFontManager.cpp", "if (!CFiles::DoesFileExist(wstrFontFilepath.c_str())) {\n\t\t\twstrFontFilepath = wstrFontDirectoryPath + wstrFont2;", "if (!CFiles::DoesFileExist(wstrFont2Filepath.c_str())) {\n\t\t\twstrFont2Filepath = wstrFontDirectoryPath + wstrFont2;")
edit("DROD/Main.cpp", 'INIKey::Font1, "tomnr.ttf"', 'INIKey::Font1, "times.ttf"')
edit("DROD/Main.cpp", 'INIKey::Font2, "epilog.ttf"', 'INIKey::Font2, "times.ttf"')

edit("DROD/Main.cpp", 'INIKey::Language, "Eng"', 'INIKey::Language, "Rus"')
edit("DROD/Main.cpp", "Files.TryToFindDataPath();", "return MID_DatMissing; // Never fall back to the installed game.")

edit("DROD/Main.cpp", "SDL_Quit(); //close game window last of all", "extern void closePad(); closePad();\n    SDL_Quit(); //close game window last of all")

import runpy
runpy.run_path(str(here/"locale.py"))
# Desktop overlay. Applied only to fresh upstream source files.
for name in ("menu.inc","library.cpp","locale.inc"):
    shutil.copyfile(here / name, name)
edit("DROD/Main.cpp", "g_pTheSM->InsertReturnScreen(SCR_SelectPlayer);", "g_pTheSM->ClearReturnScreens();")
edit("DROD/Main.cpp", "eNextScreen = (SCREENTYPE)g_pTheSM->ActivateScreen(eNextScreen);", '#include "../menu.inc"')
edit("DRODLib/DbBase.cpp", "//Try the localization DB if it's loaded", '#include "../locale.inc"\n\t//Try the localization DB if it\'s loaded')
edit("DROD/SettingsScreen.cpp", "UpdateWidgetsFromPlayerData(this->pCurrentPlayer);", """UpdateWidgetsFromPlayerData(this->pCurrentPlayer);
    if (getenv("DROD_SETTINGS_TEST")) {
        auto tabs = static_cast<CTabbedMenuWidget*>(GetWidget(TAG_MENU));
        for (int i=0;i<4;i++) {
            tabs->SelectTab(i);
            Paint(false);
            char path[] = "settings0.bmp";
            path[8] += i;
            if (SDL_SaveBMP(GetDestSurface(),path)) std::_Exit(54);
        }
        std::_Exit(0);
    }""")

edit("DROD/SettingsScreen.cpp","CX_LOUD_LABEL = 40;", "CX_LOUD_LABEL = 88;")
edit("DROD/SettingsScreen.cpp","FAST_LABEL_W = 40;", "FAST_LABEL_W = 88;")
# Classic graphics compatibility. Keep original IDs in the user's files.
shutil.copyfile(here.parent / "compat/classic_tiles.h", "classic_tiles.h")
bitmap = "DROD/DrodBitmapManager.cpp"
edit(bitmap, '#include "TileImageConstants.h"', '''#include "TileImageConstants.h"
#include "../classic_tiles.h"
extern bool isClassic();''')
edit(bitmap, "//If style is explicitly defined, accept it.", """if (isClassic()) {
        if (const char* mapped=kddStyle(UnicodeToUTF8(style))) {
            AsciiToUnicode(mapped,style);
            return true;
        }
    }
    //If style is explicitly defined, accept it.""")
edit(bitmap, "list<UINT>::const_iterator iIndex = MappingIndex.begin();", """
        if (isClassic() && UnicodeToUTF8(wszName)=="GeneralTiles" &&
                MappingIndex.size()==38*16 && MappingIndex.back()==1240)
            for (auto& id:MappingIndex) id=kddGeneralTile(id);
        list<UINT>::const_iterator iIndex = MappingIndex.begin();""")
edit("DROD/TileImageCalcs.cpp", "static const UINT BREATHING_FRAME_PROGRESSION",
     "if (isClassic()) return BeethroBreathingTiles[0][wO];\n    static const UINT BREATHING_FRAME_PROGRESSION")
edit("DROD/TileImageCalcs.cpp", "case M_BEETHRO: return BEETHRO_UTI[wO];",
     "case M_BEETHRO: return isClassic() ? BeethroBreathingTiles[0][wO] : BEETHRO_UTI[wO];")
for monster in ("MIMIC","GUARD"):
    edit("DROD/TileImageCalcs.cpp", f"case M_{monster}: return {monster}_UTI[wO];",
         f"case M_{monster}: return isClassic() ? MonsterTileImageArray[M_{monster}][wO] : {monster}_UTI[wO];")
edit("DROD/TileImageCalcs.cpp", "case M_SLAYER2: return SLAYER_UTI[wO];",
     "case M_SLAYER2: return isClassic() ? MonsterTileImageArray[M_SLAYER][wO] : SLAYER_UTI[wO];")
edit("DROD/ExplosionEffect.cpp", "//Draw shrinking explosion.", """extern bool isClassic();
    if (isClassic()) {
        this->wTileNo = GetRemainingFraction() > 0.5f ? TI_EXPLOSION_1 : TI_EXPLOSION_2;
        return true;
    }
    //Draw shrinking explosion.""")
edit("DROD/RoomWidget.cpp", "UINT wFillerTI;", """extern bool isClassic();
    if (isClassic()) return; // KDD's door sprites join without separate corner patches.
    UINT wFillerTI;""")
edit("DROD/DebrisEffect.cpp", "this->tileNums[0] = TI_GOLEMDEBRIS1;",
     """extern bool isClassic();
    this->tileNums[0] = isClassic() ? TI_DEBRIS_2 : TI_GOLEMDEBRIS1;""")
edit("DROD/DebrisEffect.cpp", "this->tileNums[1] = TI_GOLEMDEBRIS2;",
     "this->tileNums[1] = isClassic() ? TI_DEBRIS_1 : TI_GOLEMDEBRIS2;")
edit("DROD/StunEffect.cpp", "this->wTileNo = FRAME[frame];", """extern bool isClassic();
    static const UINT sparks[] = {TI_SPARK_1, TI_SPARK_2, TI_SPARK_3, TI_SPARK_2};
    this->wTileNo = isClassic() ? sparks[frame] : FRAME[frame];""")
# KDD has no grid masks and TSS 5.0 only provides the first. Keep native
# images and generate the missing ones after a full general tileset load.
grid_anchor = "if (!LoadTileImages(iStr->c_str(), ignoredTiles, pLoadTileSet))\n\t\t\treturn false;"
edit(bitmap, grid_anchor, grid_anchor+"""

    if (!pLoadTileSet) {
        const UINT grids[]={TI_GRID_OVERLAY,TI_GRID_OVERLAY_2,TI_GRID_OVERLAY_3,TI_GRID_OVERLAY_4};
        for (int i=0;i<4;++i) {
            const UINT id=grids[i];
            if (ignoredTiles.has(id)) continue;
            SDL_Surface* surface=GetTileSurface(id);
            SDL_Rect tile={0,int(GetTileSurfaceY(id)),int(CX_TILE),int(CY_TILE)};
            SDL_FillRect(surface,&tile,SDL_MapRGB(surface->format,TransColor[0],TransColor[1],TransColor[2]));
            SDL_Rect horizontal=tile, vertical=tile;
            horizontal.h=vertical.w=1+i/2;
            const Uint8 shade=i%2 ? 255 : 0;
            const Uint32 color=SDL_MapRGB(surface->format,shade,shade,shade);
            SDL_FillRect(surface,&horizontal,color);
            SDL_FillRect(surface,&vertical,color);
            this->TileImageTypes[id]=TIT_Transparent;
        }
    }""")
edit("DROD/TileImageCalcs.cpp", '#include "TileImageCalcs.h"', '#include "TileImageCalcs.h"\nextern bool isClassic();')
edit("DROD/TileImageCalcs.cpp","bool IsMonsterTypeAnimated(const UINT wType)\n{",
     "bool IsMonsterTypeAnimated(const UINT wType)\n{\n    if (isClassic()) return false;")
if "--audit-tiles" in sys.argv:
    import runpy
    shutil.copyfile(here.parent / "nx/kdd_language.h", "kdd_language.h")
    edit("DROD/Main.cpp", '#include "../DRODLib/Db.h"',
         '#include "../DRODLib/Db.h"\n#include "../kdd_language.h"')
    edit("DROD/Main.cpp", "Language::SetLanguage(Language::Russian);",
         '''Language::SetLanguage(nxEnglishProfile("profile/text.dat") ? Language::English : Language::Russian);
    fprintf(stderr, "KDD language: %s\\n", Language::GetLanguage()==Language::English ? "English" : "Russian");''')
    edit("DROD/Main.cpp", 'INIKey::Language, "Eng"',
         'INIKey::Language, (Language::GetLanguage()==Language::English ? "Eng" : "Rus")')
    runpy.run_path(str(here.parent / "nx/file_dialog.py"), {"change": edit})
    runpy.run_path(str(here.parent / "nx/mixer_patch.py"), {"change": edit})
    edit("DROD/Main.cpp", "Init(true, true);", 'Init(true, !SDL_getenv("DROD_AUDIO_AUDIT"));')
    shutil.copyfile(here.parent / "compat/audit_audio.inc", "audit_audio.inc")
    edit("library.cpp", '#include "DRODLib/SettingsKeys.h"',
         '#define DROD_AUDIT_CHOOSER\n#include "DRODLib/SettingsKeys.h"')
    # Dedicated PC test executable. No instrumentation in normal builds.
    shutil.copyfile(here.parent / "compat/audit_tiles.inc", "audit_tiles.inc")
    shutil.copyfile(here.parent / "compat/audit_motion.inc", "audit_motion.inc")
    edit("DROD/SelectPlayerScreen.h", "friend class CDrodScreenManager;",
         "friend class CDrodScreenManager;\n    friend void auditSaves(int);")
    # Exercise AddPlayer itself, substituting only the name dialog in the scratch audit.
    edit("DROD/SelectPlayerScreen.cpp",
         "const UINT dwTagNo = ShowTextInputMessage(MID_NewPlayerPrompt, wstrPlayerName);",
         """const UINT dwTagNo = SDL_getenv("DROD_AUDIT_SAVES")
            ? (wstrPlayerName=L"Second Delver", TAG_OK)
            : ShowTextInputMessage(MID_NewPlayerPrompt, wstrPlayerName);""")
    shutil.copyfile(here.parent / "compat/audit_exchange.inc", "audit_exchange.inc")
    shutil.copyfile(here.parent / "compat/audit_saves.inc", "audit_saves.inc")
    shutil.copyfile(here.parent / "compat/audit_memory.inc", "audit_memory.inc")
    shutil.copyfile(here.parent / "compat/memory_win.cpp", "memory_win.cpp")
    edit("CMakeLists.txt","offline.cpp pad.cpp library.cpp)", "offline.cpp pad.cpp library.cpp memory_win.cpp)")
    with open("CMakeLists.txt","a") as out:
        out.write("\ntarget_link_options(drodpc PRIVATE " + " ".join(
            "-Wl,--wrap=" + symbol for symbol in ("_Znwy","_Znay","_ZdlPv","_ZdaPv","_ZdlPvy","_ZdaPvy")) + ")\n")
    edit("FrontEndLib/EventHandlerWidget.cpp","this->bDeactivate = false; //A callee",
         """this->bDeactivate = false;
    if (SDL_getenv("DROD_MEMORY_CYCLES")) {
        extern unsigned memoryActivations;
        ++memoryActivations;
        this->bDeactivate=true;
    } //A callee""")
    shutil.copyfile(here.parent / "nx/session_clock.h", "session_clock.h")
    Path("menu.inc").write_text("""if (eNextScreen==SCR_Title) {
        if (const char* phase=SDL_getenv("DROD_AUDIT_EXCHANGE")) {
            extern void auditExchange(int);
            auditExchange(atoi(phase));
            eNextScreen=SCR_None;
            continue;
        }
        if (const char* phase=SDL_getenv("DROD_AUDIT_SAVES")) {
            extern void auditSaves(int);
            auditSaves(atoi(phase));
            eNextScreen=SCR_None;
            continue;
        }
        const UINT auditHold=SDL_getenv("DROD_AUDIT_TSS") ? 1 : 10001;
        g_pTheDB->SetHoldID(auditHold);
        auto game=static_cast<CGameScreen*>(g_pTheSM->GetScreen(SCR_Game));
        if (!g_pTheDBM->LoadGeneralTileImages()) return 27;
        game->LoadNewGame(auditHold);
        if (SDL_getenv("DROD_MEMORY_CYCLES")) {
            eNextScreen=SCR_None;
            continue;
        }
        return 61;
    }
    eNextScreen = (SCREENTYPE)g_pTheSM->ActivateScreen(eNextScreen);
    """)
    edit("DROD/GameScreen.cpp", '#include "GameScreen.h"',
         '#include "GameScreen.h"\n#include <memory>\n#include <algorithm>\n#include <FrontEndLib/Pan.h>\n#include "RaindropEffect.h"\n#include "SnowflakeEffect.h"\n#include "../audit_saves.inc"\n#include "../audit_exchange.inc"')
    edit("DROD/GameScreen.cpp", "this->pCurrentGame = g_pTheDB->GetNewCurrentGame(dwHoldID, this->sCueEvents);",
         '#include "../audit_memory.inc"\n    #include "../audit_tiles.inc"\n    this->pCurrentGame = g_pTheDB->GetNewCurrentGame(dwHoldID, this->sCueEvents);')
    edit("FrontEndLib/BitmapManager.cpp", "//Returns: surface that contains this tile\n{",
         """//Returns: surface that contains this tile
{
    extern bool auditRequested[TI_COUNT];
    if (wTileImageNo<TI_COUNT) auditRequested[wTileImageNo]=true;""")
    edit("FrontEndLib/BitmapManager.cpp", '#include "BitmapManager.h"',
         '#include "BitmapManager.h"\n#include "../DROD/TileImageConstants.h"\nbool auditRequested[TI_COUNT]={};')
    edit(bitmap, 'extern bool isClassic();', 'extern bool isClassic();\nbool auditLoaded[TI_COUNT]={};')
    for expr, marker in (("id","this->TileImageTypes[id]=TIT_Transparent;"),
                         ("wTileImageNo","styleTiles += wTileImageNo;"),
                         ("textureTile","SDL_BlitSurface(texture, &src, GetTileSurface(textureTile), &dest);")):
        edit(bitmap,marker,marker+f" auditLoaded[{expr}]=true;")
# KDD 2.0 ships only the yellow open-door sprites. Preserve the connection
# mask computed for the actual door colour and leave room logic untouched.
edit("DROD/TileImageCalcs.cpp", "return TileImages[wItemType][wCalcCode];",
     """if (wItemType >= 6 && wItemType <= 9 && isClassic())
        wItemType = 5; // T_DOOR_YO
    return TileImages[wItemType][wCalcCode];""")
edit("DROD/RoomWidget.cpp", 'this->imageFilenames.push_back(string("Fog1"));', 'extern bool isClassic();\n\tif (!isClassic()) {\n\tthis->imageFilenames.push_back(string("Fog1"));')
edit("DROD/RoomWidget.cpp", 'this->imageFilenames.push_back(string("Sunshine1"));', 'this->imageFilenames.push_back(string("Sunshine1"));\n\t}')
edit("DROD/RoomWidget.cpp", "this->playThunder.pop();\n\tif (!IsWeatherRendered())", "this->playThunder.pop();\n    extern bool isClassic();\n    if (isClassic() || !IsWeatherRendered())")
edit("DRODLib/DbRooms.cpp","this->dwDataID = (UINT) (p_DataID(row));", """this->dwDataID = (UINT) (p_DataID(row));
    // Earlier PC profiles kept the 2.0 image IDs in Rooms.
    if (dwLoadRoomID>=10001 && dwLoadRoomID<=10438 && this->dwDataID && this->dwDataID<=627)
        this->dwDataID+=10000;""")
replace_all("DROD/GameScreen.cpp", "g_pTheDB->GetHoldID() != g_pTheDB->Holds.GetHoldIDWithStatus(CDbHold::Tutorial))", "this->pCurrentGame && this->pCurrentGame->pHold->status != CDbHold::Tutorial)")
title = "DROD/TitleScreen.cpp"
# The startup chooser uses the same settings path as SelectPlayerScreen.
edit("DROD/GameScreen.h", "bool     UnloadGame();",
     "using CDrodScreen::EnablePlayerSettings;\n\tbool     UnloadGame();")
edit(title, "SetTitleScreenSkin();", """extern void rememberCampaign(UINT,UINT);
    rememberCampaign(dwPlayerID,g_pTheDB->GetHoldID());
    SetTitleScreenSkin();""")
edit("DROD/SelectPlayerScreen.cpp", "void CSelectPlayerScreen::SetPlayerHold(const UINT dwPlayerID) const\n//Set active hold to the last one player was playing.\n{",
     """void CSelectPlayerScreen::SetPlayerHold(const UINT dwPlayerID) const
{
    extern UINT playerCampaign(UINT);
    if (const UINT preferred=playerCampaign(dwPlayerID)) {
        g_pTheDB->SetHoldID(preferred);
        return;
    }""")
shutil.copyfile(here / "title.inc", "title.inc")
edit(title, "#define TITLE_BORDER_JTRH        (4)", "extern bool isClassic();\n#define TITLE_BORDER_JTRH (isClassic() ? 0 : 4)")
edit(title, "#define TITLE_BACKGROUND_KDD     (6)", "#define TITLE_BACKGROUND_KDD (isClassic() ? 1 : 6)")
edit(title, 'this->imageFilenames.push_back(string("TitleLightMask"));', """if (isClassic()) {
        this->imageFilenames.push_back("TitleBorder");
        this->imageFilenames.push_back("TitleKDD");
    } else {
    this->imageFilenames.push_back(string("TitleLightMask"));""")
edit(title, 'this->imageFilenames.push_back(string("TitleTSSRocks2"));', 'this->imageFilenames.push_back(string("TitleTSSRocks2"));\n    }')
edit(title, "//Game title logo.", """//Game title logo.
    if (isClassic()) {
        AddWidget(new CImageWidget(TAG_TITLE_KDD, X_TITLE_KDD, Y_TITLE_KDD, L"TitleDRODKDD"));
    } else {""")
edit(title, "//Caravel logo.", "} // Game logos\n    //Caravel logo.\n    if (CFiles::DoesFileExist((CFiles::GetResPath()+L\"\\\\Bitmaps\\\\CaravelLogoSE.jpg\").c_str())) {")
edit(title, "//Option menu.", "} // Optional logos\n    //Option menu.")
for method in ("Hide","Show"):
    edit(title, f"pWidget->{method}();", f"if (pWidget) pWidget->{method}();")
replace_all(title, "if (!pCaravelLogo->IsVisible()) {", "if (!pCaravelLogo) return;\n\tif (pCaravelLogo->IsVisible() == false) {")
edit(title,"this->hold_status = GetHoldStatus();","this->hold_status = g_pTheDB->GetHoldID() == 1 && !isClassic() ? CDbHold::TSS : CDbHold::KDD;")
edit(title,"UINT dwTutorialHoldID = g_pTheDB->Holds.GetHoldIDWithStatus(CDbHold::Tutorial);",
     "UINT dwTutorialHoldID = this->dwNonTutorialHoldID == 1 ? 2 : 10002;")
edit(title,"CDrodScreen::OnBetweenEvents();",'CDrodScreen::OnBetweenEvents();\n#include "../title.inc"')
edit(title, "const bool bDemo = !IsGameFullVersion();", "const bool bDemo = false; // Offline build has no storefront")
# The commercial exit artwork contains the purchase button itself. Keep
# the current screen visible and use the normal confirmation dialog.
edit(title,"case MNU_QUIT:\n\t\treturn SelectSellScreen();","""case MNU_QUIT:
        return ShowYesNoMessage(MID_ReallyQuit)==TAG_YES ? SCR_None : SCR_Title;""")
edit("DROD/DrodScreen.cpp","""//Instead of quitting, go to the sell screen when this happens.
	GoToScreen(SelectSellScreen());
	return false;""","""this->bQuitPrompt = true;
    const bool quit = CScreen::OnQuit();
    this->bQuitPrompt = false;
    return quit;""")
edit(title, "wSetPos = MNU_CONTINUE; break;", """CMenuWidget* menu = this->pMenu->IsVisible() ? this->pMenu : this->pPlayMenu;
                const UINT selected = menu->GetOnOption();
                wSetPos = selected == UINT(-1) ? MNU_CONTINUE : TitleSelection(selected);
                break;""")
edit("FrontEndLib/MenuWidget.cpp", "WCHAR wc = TranslateUnicodeKeysym(KeyboardEvent.keysym, false);", """const SDL_Keycode key = KeyboardEvent.keysym.sym;
    if (key == SDLK_UP || key == SDLK_DOWN) {
        const int count = int(this->options.size());
        const int step = key == SDLK_UP ? -1 : 1;
        int pos = this->nOnOption < 0 && step < 0 ? 0 : this->nOnOption;
        for (int i=0; i<count; ++i) {
            pos = (pos+step+count)%count;
            if (this->options[pos]->bEnabled) {
                this->nOnOption = pos;
                RequestPaint();
                break;
            }
        }
        return;
    }
    WCHAR wc = TranslateUnicodeKeysym(KeyboardEvent.keysym, false);""")
edit("DROD/GameScreen.cpp","InitKeysymToCommandMap(settings);","""InitKeysymToCommandMap(settings);
    extern bool laptopControls;
    string keyboard;
    laptopControls = CFiles::GetGameProfileString(INISection::Localization, INIKey::Keyboard, keyboard) && keyboard=="1";""")
edit("DROD/HoldSelectScreen.cpp","void CHoldSelectScreen::OnBetweenEvents()\n{", """void CHoldSelectScreen::OnBetweenEvents()
{
    if (getenv("DROD_HOLDS_TEST")) {
        const auto list = this->pHoldListBoxWidget;
        if (list->GetLineWithKey(10001)<0 || list->GetLineWithKey(10004)<0 ||
            (list->GetLineWithKey(1)>=0) != g_pTheDB->Holds.Exists(1) ||
            list->GetItemCount() != (g_pTheDB->Holds.Exists(1) ? 3u : 2u)) std::_Exit(60);
        std::_Exit(SDL_SaveBMP(GetDestSurface(),"holds.bmp") ? 57 : 0);
    }""")
# Russian KDD 2.0 has entrance text but no ShowDescription column. Metakit
# supplies zero for the missing field, which DROD 5 interprets as DD_No.
# Restrict the fallback to KDD, its two tutorials and the bonus hold.
edit("DRODLib/DbHolds.cpp", 'if (!pEntrance) throw CException("CDbHold::LoadEntrances");', '''if (!pEntrance) throw CException("CDbHold::LoadEntrances");
        const UINT descriptionID = p_DescriptionMessageID(row);
        const bool kddIntro = this->dwHoldID == 10001 && descriptionID >= 10570 && descriptionID <= 10596;
        const bool schoolIntro = (this->dwHoldID == 10002 && descriptionID == 10644) ||
                                 (this->dwHoldID == 10003 && descriptionID == 10686);
        const bool choiceIntro = this->dwHoldID == 10004 && (descriptionID == 10749 || descriptionID == 10753);
        if ((kddIntro || schoolIntro || choiceIntro) && pEntrance->eShowDescription == CEntranceData::DD_No)
            pEntrance->eShowDescription = CEntranceData::DD_Once;''')
# Faces.png in Russian KDD 2.0 has seven columns and different NPCs.
# Use the actual sheet dimensions so Expanded and replacement sheets
# continue to use their native 5.2 layout.
edit("DROD/FaceWidget.cpp", "//Bounds check -- just revert to default if this face frame is not loaded.", """// Physical sheet positions are not FACE_FRAME values (slot 38 is FF_None).
            int slot = eFrame == FF_None || eFrame == FF_Default ? -1 : int(eFrame);
            if (images[0]->w == 918 && images[0]->h == 991) {
                switch (eFrame) {
                    case FF_Citizen4: slot=4*FACES_IN_ROW+3; break; // instructor
                    case FF_84thNegotiator: slot=2*FACES_IN_ROW+3; break;
                    case FF_39thSlayer: case FF_Slayer: slot=FACES_IN_ROW+3; break;
                    case FF_Citizen1: slot=3*FACES_IN_ROW+3; break;
                    case FF_Citizen2: slot=3*FACES_IN_ROW+4; break;
                    case FF_GoblinKing: slot=3*FACES_IN_ROW+5; break;
                    case FF_Goblin: slot=3*FACES_IN_ROW+6; break;
                    case FF_MudCoord: slot=4*FACES_IN_ROW+4; break;
                    case FF_RockGolem: slot=4*FACES_IN_ROW+5; break;
                    case FF_TarTech: slot=4*FACES_IN_ROW+6; break;
                    case FF_Guard: slot=5*FACES_IN_ROW; break;
                    default:
                        // Beethro and Halph retain the same positions.
                        if (slot > FF_Talking_Blinking || (slot > FF_HalphNervous && slot%FACES_IN_ROW > 2))
                            slot=-1;
                        break;
                }
            }""")
edit("DROD/FaceWidget.cpp", "eFrame == FF_None || eFrame == FF_Default || yFace(eFrame) >= (UINT)this->images[0]->h",
     "slot < 0 || xFace(slot)+CX_FACE > (UINT)images[0]->w || yFace(slot)+CY_FACE > (UINT)images[0]->h")
edit("DROD/FaceWidget.cpp", "MAKE_SDL_RECT(xFace(eFrame), yFace(eFrame), this->w, this->h)",
     "MAKE_SDL_RECT(xFace(slot), yFace(slot), this->w, this->h)")
# The minimal database lacks the original author records.
for table in ("DbHolds", "DbLevels"):
    edit(f"DRODLib/{table}.cpp", 'if (dwPlayersRowI == ROW_NO_MATCH) {ASSERT(!"Bad player row."); return NULL;}',
         "if (dwPlayersRowI == ROW_NO_MATCH) return wszEmpty;")
edit("DROD/HoldSelectScreen.cpp","const UINT CX_HOLDFILTER_LABEL = 50;", "const UINT CX_HOLDFILTER_LABEL = 75;")
# Both game databases supply pre-installed campaigns.
edit("DROD/HoldSelectScreen.cpp", "bool CanDeleteHold(const CDbHold::HoldStatus status)\n{",
     """bool CanDeleteHold(const CDbHold::HoldStatus status, const UINT id)
{
    if (id == 1 || (id >= 10001 && id <= 10004)) return false;""")
edit("DROD/HoldSelectScreen.cpp", "if (!CanDeleteHold(pHold->status))", "if (!CanDeleteHold(pHold->status, holdID))")
edit("DROD/HoldSelectScreen.cpp", "bHoldAuthor || CanDeleteHold(pHold->status)", "CanDeleteHold(pHold->status, pHold->dwHoldID)")
