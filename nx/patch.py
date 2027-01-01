from pathlib import Path
import shutil,re
shutil.copyfile(Path(__file__).with_name("CMakeLists.txt"),"CMakeLists.txt")
for folder in ("BackEndLib","FrontEndLib","DROD","DRODLib","."):
    for file in Path(folder).iterdir():
        if file.suffix not in (".h",".cpp",".inc"): continue
        data=file.read_bytes()
        new=data.replace(b"__linux__",b"__SWITCH__")
        if file.name in ("Main.cpp","Screen.cpp","Date.cpp"):
            new=data.replace(b"GetAppPath(argv[0], wstrPath);",b'extern const char16_t* nxAppPath(); wstrPath = nxAppPath();')
        if file.name=="PortsBase.h":
            new=new.replace(b"// MinGW uses Windows WCHAR",b"#define USE_CXX11 1")
        if folder=="." or file.name in ("DbRooms.cpp","TitleScreen.cpp","Files.cpp"):
            new=re.sub(rb'\bL"',b'u"',new)
            for path in (b"profile",b"Data",b"Fonts",b"Bitmaps",b"classic.flag",b"ru.tsv",b"ru-tss.tsv",b"times.ttf",b"CaravelLogoSE.jpg"):
                new=new.replace(b"\\\\"+path,b"/"+path)
        if data!=new: file.write_bytes(new)
Path("config.h").write_text("#define HAVE_MEMMOVE 1\n#define HAVE_UNISTD_H 1\n")
def change(name, old, new):
    p=Path(name)
    data=p.read_bytes()
    assert old.encode() in data,old
    p.write_bytes(data.replace(old.encode(),new.encode(),1))

main=Path("DROD/Main.cpp")
shutil.copyfile(Path(__file__).with_name("kdd_language.h"),"kdd_language.h")
change(main,'Language::SetLanguage(Language::Russian);',
       '''extern bool nxEnglish;
    Language::SetLanguage(nxEnglish ? Language::English : Language::Russian);''')
change(main,'INIKey::Language, "Eng"', 'INIKey::Language, (Language::GetLanguage()==Language::English ? "Eng" : "Rus")')
data=main.read_bytes()
pos=data.index(b"\nMESSAGE_ID CheckAvailableMemory()")
start=data.index(b"\n{",pos)
end=data.index(b"\n}",start)
main.write_bytes(data[:start]+b"""
{
    // libnx has already reserved the heap. Let actual allocations report failure.
    return MID_Success;"""+data[end:])
change(main,"#  error Disallow running more than one instance of the app at a time.","return false;")
shutil.copyfile(Path(__file__).with_name("display.h"),"display.h")
change(main,'#include "../DRODLib/Db.h"', '#include "../DRODLib/Db.h"\n#include "../display.h"')
change(main,"UniquePtr<SDL_Window, SDL_DestroyWindow> window((",
       """extern bool nxDocked();
    const SDL_Point outputSize=NxDisplay::initial(nxDocked());
    UniquePtr<SDL_Window, SDL_DestroyWindow> window((""")
change(main,"CScreen::CX_SCREEN, CScreen::CY_SCREEN, CScreen::bAllowWindowed ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP","outputSize.x, outputSize.y, NxDisplay::flags")
change(main,"MESSAGE_ID ret = Init(true, true);","CScreen::bAllowWindowed = false;\n    MESSAGE_ID ret = Init(false, false);")
shutil.copyfile(Path(__file__).with_name("platform.cpp"),"platform.cpp")
shutil.copyfile(Path(__file__).with_name("startup.h"),"startup.h")
shutil.copyfile(Path(__file__).with_name("save_journal.h"),"save_journal.h")
shutil.copyfile(Path(__file__).with_name("profile_backup.h"),"profile_backup.h")
db=Path("DRODLib/DbBase.cpp")
raw=db.read_bytes()
start=raw.index(b"\t\tif (CDbBase::bDirtyData)",raw.index(b"void CDbBase::Commit()"))
end=raw.index(b"#endif",start)
db.write_bytes(raw[:start]+b"""        extern void nxCommit(c4_Storage* const (&)[5]);
        c4_Storage* dirty[] = {
            bDirtyData ? m_pDataStorage : nullptr,
            bDirtyHold ? m_pHoldStorage : nullptr,
            bDirtyPlayer ? m_pPlayerStorage : nullptr,
            bDirtySave ? m_pSaveStorage : nullptr,
            bDirtyText ? m_pTextStorage : nullptr
        };
        nxCommit(dirty);
"""+raw[end:])
# Flush Metakit's open SD handles before retiring the rollback copy.
io=Path("nx_fileio.cpp")
io.write_bytes(b"#include <unistd.h>\n"+Path("../metakit-079ae8b/src/fileio.cpp").read_bytes())
change(io,"if (fflush(_file) < 0) {","if (fflush(_file) < 0 || fsync(fileno(_file)) < 0) {")
io.write_bytes(io.read_bytes().replace(b"_failure = ferror(_file);",b"_failure = 1;"))
change("FrontEndLib/Screen.cpp","#include <BackEndLib/Dyn.h>","")
change("BackEndLib/Files.cpp","mode_t oldmask = umask(0);","")
change("BackEndLib/Files.cpp","umask(oldmask);","")
# hbmenu does not guarantee a PATH or Linux desktop helpers.
# The bundled .hold files live with game data, outside writable profiles.
# Keep the last hold directory separate from demos and player files.
change("DROD/DrodScreen.cpp", 'WSTRING wstrImportPath = pCurrentPlayer ? pCurrentPlayer->Settings.GetVar("ImportPath",',
       """const bool importingHold=(extensionTypes & EXT_HOLD)!=0;
    const char* importKey=importingHold ? "HoldImportPath" : "ImportPath";
    if (importingHold) {
        const WSTRING bundled=Files.GetResPath()+wszSlash+wszDefExportDir;
        if (CFiles::IsValidPath(bundled.c_str())) wstrDefExportPath=bundled;
    }
    WSTRING wstrImportPath = pCurrentPlayer ? pCurrentPlayer->Settings.GetVar(importKey,""")
change("DROD/DrodScreen.cpp", 'SetVar("ImportPath", wstrImportPath.c_str())',
       'SetVar(importKey, wstrImportPath.c_str())')
# libnx paths use sdmc:/; checking POSIX execute permissions on FAT is unnecessary.
change("BackEndLib/Files.cpp", """return !access(strDirPath.c_str(), R_OK | X_OK)
\t\t\t&& (!stat(strDirPath.c_str(), &buf) ? S_ISDIR(buf.st_mode) : false);""",
       "return !stat(strDirPath.c_str(), &buf) && S_ISDIR(buf.st_mode);")
change("BackEndLib/Files.cpp", """char *szCurExt = pDirent->d_name + strlen(pDirent->d_name) - strExt.length();
\t\t\t\tif (szCurExt < pDirent->d_name || (strcmp(strExt.c_str(), szCurExt)))""",
       """const string name(pDirent->d_name);
                if (name.size()<=strExt.size() || name[name.size()-strExt.size()-1]!='.' ||
                    strcasecmp(strExt.c_str(),name.c_str()+name.size()-strExt.size()))""")
change("DRODLib/DbXML.cpp", "gzFile gzf = openGZipFile(wszFilename);",
       "gzFile gzf = openGZipFile(wszFilename);\n        if (!gzf) return false;")
change("DRODLib/DbXML.cpp", "CDbXML::streamingOut.reset();\n\t\t\treturn false;",
       "CDbXML::streamingOut.reset();\n            gzclose(gzf);\n            return false;")
files=Path("BackEndLib/Files.cpp")
raw=files.read_bytes()
a=raw.index(b"// add script bin to end of path")
raw=raw[:a]+raw[raw.index(b"#endif",a):]
# libnx need not return a ".." entry. Close each directory even on an
# empty listing, and don't require a POSIX execute bit for FAT directories.
a=raw.index(b"pDir = opendir(sbuffer.c_str());",raw.index(b"bool CFiles::GetDirectoryList("))
b=raw.index(b"#  endif",a)
raw=raw[:a]+b"""pDir = opendir(sbuffer.c_str());
    if (!pDir) return false;
    if (sbuffer!="sdmc:/" && sbuffer!="/") wstrDirs.insert(wszParentDir);
    if (!sbuffer.empty() && sbuffer.back()!='/') sbuffer+='/';
    const auto len=sbuffer.size();
    while (dirent* entry=readdir(pDir)) {
        const char* name=entry->d_name;
        if (name[0]=='.' && (!bShowHidden || !strcmp(name,".") || !strcmp(name,".."))) continue;
        sbuffer.resize(len);
        sbuffer+=name;
        struct stat st;
        if (!stat(sbuffer.c_str(),&st) && S_ISDIR(st.st_mode)) {
            WSTRING label;
            CPathToUnicode(name,label);
            wstrDirs.insert(label);
        }
    }
    closedir(pDir);
"""+raw[b:]
# Replace desktop home/mount discovery with shortcuts to the SD folders.
a=raw.index(b"{",raw.index(b"bool CFiles::GetDriveList("))
b=raw.index(b"\n}",a)
raw=raw[:a]+b"""{
    drives.clear();
    for (const auto& path : {GetResPath()+wszSlash+wszDefExportDir,
                              GetDatPath()+wszSlash+wszDefExportDir, WSTRING(u"sdmc:/")}) {
        if (IsValidPath(path.c_str())) drives.push_back(WSTRING(u"[ ")+path+u" ]");
    }
    return true;"""+raw[b:]
files.write_bytes(raw)
change("FrontEndLib/FileDialogWidget.cpp","else if (nSlashLoc == 0)",
       """else if (nSlashLoc==5 && this->dirpath.compare(0,6,u"sdmc:/")==0)
            this->dirpath.resize(6);
        else if (nSlashLoc == 0)""")
change("FrontEndLib/FileDialogWidget.cpp","wstrDirname[0] == W_t('[')",
       """wstrDirname.compare(0,8,u"[ sdmc:/")==0 && wstrDirname.size()>=10 &&
            wstrDirname.compare(wstrDirname.size()-2,2,u" ]")==0""")
change(main,"int main(int argc, char *argv[])","extern void nxStart();\nint main(int argc, char *argv[])")
raw=main.read_bytes()
pos=raw.index(b"{",raw.index(b"int main(int argc, char *argv[])"))+1
main.write_bytes(raw[:pos]+b"\n    nxStart();\n"+raw[pos:])
change(main,'if (!ret) SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); if (ret) fprintf(stderr, "init=%d %s\\n", int(ret), SDL_GetError()); fflush(stderr);',
       '''fprintf(stderr,"init result %d\\n",int(ret));
    if (!ret) { extern void startPad(); startPad(); fprintf(stderr,"pad ready\\n"); }''')
change(main,"extern void nxStart();",'''extern void nxStart();
extern void nxInitError(const char*,int);
extern bool nxEnglish;
static const char* nxStage=nullptr;''')
change(main,"if (ret != static_cast<MESSAGE_ID>(-1))\n\t\t\tDisplayInitErrorMessage(ret);",
       "nxInitError(nxStage,int(ret));")
change("start.inc","delete p; return 24;",'delete p; nxInitError(nxEnglish ? "Creating player" : "Создание игрока",24); return 24;')
change("start.inc","g_pTheDB->Commit();","g_pTheDB->Commit(); extern void nxScheduledBackup(); nxScheduledBackup();")
labels={"graphics":"Видеорежим","bitmaps":"Графика","fonts":"Шрифты","screens":"Интерфейс",
        "database":"Базы данных","sound":"Звук"}
for stage, call in (
    ("graphics","ret = InitGraphics();"),
    ("bitmaps","MESSAGE_ID ret = (MESSAGE_ID)g_pTheDBM->Init();"),
    ("fonts","ret = (MESSAGE_ID)g_pTheDFM->Init();"),
    ("screens","ret = (MESSAGE_ID)g_pTheDSM->Init();"),
    ("database","ret = InitDB();"),
    ("sound","ret = InitSound(bNoSound);"),
):
    change(main,call, f'nxStage=nxEnglish ? "{stage.title()}" : "{labels[stage]}"; fprintf(stderr,"{stage} start\\n");\n\t{call}\n\tfprintf(stderr,"{stage} result %d\\n",int(ret));')
change(main,"if (!g_pTheSM->GetScreen(SCR_Game))",'nxStage=nxEnglish ? "Game screen" : "Игровой экран";\n\tif (!g_pTheSM->GetScreen(SCR_Game))')
change(main,"sdl_error:",'sdl_error:\n\t\tfprintf(stderr,"SDL error: %s\\n",SDL_GetError());')
# The SDL Switch backend can lack a mouse cursor. Keep the array for GetCursor.
change("DROD/DrodScreenManager.cpp","FreeCursors();\n\t\t\treturn false;",
       'fprintf(stderr,"optional cursor %u unavailable: %s\\n",nIndex,SDL_GetError());')
change("title.inc","pollPad(true,false);",'''pollPad(true,false);
    static bool logged=false;
    if (!logged) { logged=true; fprintf(stderr,"title ready\\n"); fflush(stderr); }''')
change("capture.inc","pollPad(false,laptopControls);",'''// Input belongs to the active event handler, not a background game callback.
    static UINT lastRoom=0;
    if (lastRoom != pCurrentGame->pRoom->dwRoomID) {
        lastRoom=pCurrentGame->pRoom->dwRoomID;
        fprintf(stderr,"hold %u room %u\\n",pCurrentGame->pHold->dwHoldID,lastRoom);
        fflush(stderr);
    }''')
change("FrontEndLib/EventHandlerWidget.cpp","\t\tOnBetweenEvents();",
       "\t\textern void nxPollInput(CEventHandlerWidget*); nxPollInput(this);\n\t\tif (!IsDeactivating()) OnBetweenEvents();")
change(main,"extern void closePad(); closePad();","")
shutil.copyfile(Path(__file__).with_name("pad.cpp"),"pad.cpp")
shutil.copyfile(Path(__file__).with_name("touch.h"),"touch.h")

change("title.inc","pollPad(true,false);","")
with open("library.cpp","a") as out:
    out.write("""
#include "DROD/DrodScreenManager.h"
void nxPollInput(CEventHandlerWidget* widget) {
    const bool game=widget->GetType()==WT_Screen && static_cast<CScreen*>(widget)->GetScreenType()==SCR_Game;
    extern bool laptopControls;
    extern void pollPad(bool,bool);
    pollPad(!game,game && laptopControls);
    extern void nxPoint(CEventHandlerWidget*);
    nxPoint(game ? nullptr : widget);
}
""")
# Switch navigation is isolated from gameplay, keyboard and touch events.
for filename in ("focus.h","pointer.h","navigation.inc","hints.inc","help.inc","diagnostics.inc","frame_stats.h"):
    shutil.copyfile(Path(__file__).with_name(filename),filename)
# Keep the optional KDD manual and add a built-in controller guide.
browser="DROD/BrowserScreen.cpp"
change("FrontEndLib/HTMLWidget.h","bool           HasLoadedFile()", """int HelpOffset() const { int x,y; GetScrollOffset(x,y); return y; }
    bool           HasLoadedFile()""")
change("DROD/BrowserScreen.h","static void SetPageToLoad", """bool HelpKey(SDL_Keycode key);
    SDL_Rect HelpFocus();
    bool HasManual() const {return pBrowser->IsVisible();}
    static void SetPageToLoad""")
change("DROD/BrowserScreen.h","CLabelWidget *pTitle;", """int guidePage = 0;
    UINT linkTag = 0;
    bool manualLoaded = false;
    void DisplayManual(bool show);
    bool TurnGuide(int direction);
    void ShowGuide();
    CLabelWidget *guideHead[3], *guideBody[3];
    CLabelWidget *pTitle;""")
change(browser,"this->pBrowser->AddWidget(this->pHTML);", """this->pBrowser->AddWidget(this->pHTML);
    for (int i=0;i<3;++i) {
        AddWidget(guideHead[i]=new CLabelWidget(0,58,98+199*i,w-116,36,F_Header,NULL));
        AddWidget(guideBody[i]=new CLabelWidget(0,58,142+199*i,w-116,145,F_Message,NULL));
    }""")
change(browser,"return bSuccess;", """manualLoaded=bSuccess;
    DisplayManual(bSuccess);
    return true;""")
change(browser,"if (dwTagNo >= TAG_HYPERLINK_START)", """linkTag=0;
    if (!pBrowser->IsVisible()) {
        switch (dwTagNo) {
            case TAG_BACK_BUTTON: TurnGuide(-1); break;
            case TAG_FORWARD_BUTTON: TurnGuide(1); break;
            case TAG_INDEX_BUTTON: TurnGuide(-guidePage); break;
            case TAG_RETURN_BUTTON: case TAG_ESCAPE:
                if (manualLoaded) DisplayManual(true);
                else GoToScreen(SCR_Return);
                break;
        }
        return;
    }
    if (dwTagNo >= TAG_HYPERLINK_START)""")
change(browser,"CScreen::OnKeyDown(dwTagNo, Key);", """CScreen::OnKeyDown(dwTagNo, Key);
    if (!pBrowser->IsVisible()) {
        if (Key.keysym.sym==SDLK_PAGEUP) TurnGuide(-1);
        if (Key.keysym.sym==SDLK_PAGEDOWN) TurnGuide(1);
        return;
    }""")
change(browser,"//Mouse wheel scrolls", """if (Wheel.y && TurnGuide(Wheel.y>0 ? -1 : 1)) return;
    //Mouse wheel scrolls""")
change(browser,"//Since browser takes", """if (!pBrowser->IsVisible()) {
        SDL_BlitSurface(images[0],nullptr,GetDestSurface(),nullptr);
        PaintChildren();
        if (bUpdateRect) UpdateRect();
        return;
    }
    //Since browser takes""")
with open(browser,"a") as out:
    out.write('\n#include "../help.inc"\n')
with open("library.cpp","a") as out:
    out.write('\nextern unsigned nxGameTicks();\n#include "navigation.inc"\n')
change("DROD/TitleScreen.cpp","pDemoScreen->SetReplayOptions(false);\n\t\t\t\t\treturn SCR_Demo;",
       "pDemoScreen->SetReplayOptions(true);\n\t\t\t\t\treturn SCR_Demo;")
# New rooms inherit the first list item. Classic has no Aboveground tiles.
change("DROD/EditSelectScreen.cpp","loadedStyles.insert(*ini_style);","""{
                    extern bool isClassic();
                    const auto name=UnicodeToUTF8(*ini_style);
                    if (!isClassic() || name=="Foundation" || name=="Deep Spaces" || name=="Iceworks")
                        loadedStyles.insert(*ini_style);
                }""")
change("classic_tiles.h",'if (name=="Forest")', '''if (name=="Aboveground" || name=="Badlands" || name=="Beach") return "Foundation";
    if (name=="Forest")''')
change("DROD/DrodBitmapManager.cpp","style = wszDefaultStyleName;",
       '''if (isClassic()) AsciiToUnicode("Foundation",style);
        else style = wszDefaultStyleName;''')
handler="FrontEndLib/EventHandlerWidget.cpp"
change(handler,"//Process events in loop below.",
       "extern void nxCancelTouch(); nxCancelTouch();\n    //Process events in loop below.")
change(handler,"CBitmapManager::bGameHasFocus = false;",
       "extern void nxInterruptInput(); nxInterruptInput();\n    CBitmapManager::bGameHasFocus = false;")
# Dispatch logical coordinates directly to the active handler, including modal
# dialogs. Never leave a queued mouse-up for the next screen.
change(handler,"//Get any events waiting in the queue.", """extern bool nxTouch(CEventHandlerWidget*,int&,int&);
        int tx,ty;
        if (bWindowHasFocus && nxTouch(this,tx,ty)) {
            SDL_Event touch{};
            touch.type=SDL_MOUSEMOTION;
            touch.motion.which=SDL_TOUCH_MOUSEID;
            touch.motion.x=tx;
            touch.motion.y=ty;
            HandleEvent(touch);
            if (!IsDeactivating()) {
                touch=SDL_Event{};
                touch.type=SDL_MOUSEBUTTONDOWN;
                touch.button.which=SDL_TOUCH_MOUSEID;
                touch.button.button=SDL_BUTTON_LEFT;
                touch.button.state=SDL_PRESSED;
                touch.button.x=tx;
                touch.button.y=ty;
                HandleEvent(touch);
                if (!IsDeactivating()) {
                    touch.type=SDL_MOUSEBUTTONUP;
                    touch.button.state=SDL_RELEASED;
                    HandleEvent(touch);
                }
                if (!IsDeactivating()) {
                    auto field=GetSelectedWidget();
                    if (field && field->GetType()==WT_TextBox &&
                            field==GetWidgetContainingCoords(tx,ty,WT_Unspecified)) {
                        SDL_KeyboardEvent key{};
                        key.type=SDL_KEYDOWN;
                        key.keysym.unused=0x4e585041;
                        key.keysym.sym=SDLK_RETURN;
                        field->HandleKeyDown(key);
                    }
                }
            }
        }
        //Get any events waiting in the queue.""")
change("DROD/RoomWidget.cpp","//Interface for mouse-inputted commands.", """if (Button.which==SDL_TOUCH_MOUSEID) {
            // Inspection only, even when placing a double or touching a clone.
            this->wHighlightX=wX;
            this->wHighlightY=wY;
            this->pHighlitMonster=this->pRoom->GetMonsterAtSquare(wX,wY);
            HighlightSelectedTile();
            DisplayRoomCoordSubtitle(wX,wY);
            return;
        }
        //Interface for mouse-inputted commands.""")
change(handler, """const SDL_KeyboardEvent &KeyboardEvent)   //(in) Event to handle.
{
	//Remember information that will be used""","""const SDL_KeyboardEvent &original)   //(in) Event to handle.
{
    SDL_KeyboardEvent KeyboardEvent=original;
    if (KeyboardEvent.keysym.unused==0x4e585041) {
        StopKeyRepeating();
        extern bool nxRoute(CEventHandlerWidget&,const std::list<CWidget*>&,SDL_KeyboardEvent&);
        std::list<CWidget*> visible;
        for (auto w:FocusList) if (w->IsSelectable()) visible.push_back(w);
        if (nxRoute(*this,visible,KeyboardEvent)) return;
        CWidget* target=GetSelectedWidget();
        if (KeyboardEvent.keysym.sym==SDLK_RETURN && target) {
            // Deliver A once. Never arm keyboard repeat with a translated key.
            if (target->GetType()==WT_OptionButton || target->GetType()==WT_Button) {
                KeyboardEvent.keysym.sym=SDLK_SPACE;
                KeyboardEvent.keysym.scancode=SDL_SCANCODE_SPACE;
                target->HandleKeyDown(KeyboardEvent);
                return;
            }
            if (target->GetType()==WT_TextBox) {
                target->HandleKeyDown(KeyboardEvent);
                return;
            }
        }
    }
	//Remember information that will be used""")
change("FrontEndLib/TextBoxWidget.cpp","const SDL_Keycode key = KeyboardEvent.keysym.sym;", """
    if (KeyboardEvent.keysym.unused==0x4e585041 && KeyboardEvent.keysym.sym==SDLK_RETURN) {
        extern bool nxKeyboard(std::string&,unsigned,bool,bool);
        std::string value=UnicodeToUTF8(WSTRING(GetText()));
        if (nxKeyboard(value,wMaxTextLength,bDigitsOnly,bIsPassword)) {
            SetText(UTF8ToUnicode(value.c_str()).c_str());
            RequestPaint();
            if (auto h=GetEventHandlerWidget()) {
                h->OnTextInput(GetTagNo(), SDL_TextInputEvent{});
                auto ok=h->GetWidget(TAG_OK,true);
                if (h->GetType()==WT_Dialog && ok && ok->IsActive()) h->SelectWidget(ok);
            }
        }
        return;
    }
    const SDL_Keycode key = KeyboardEvent.keysym.sym;""")
change("FrontEndLib/DialogWidget.cpp","if (bSelectFirstWidget)\n\t\tSelectFirstWidget(false);","""if (bSelectFirstWidget) {
        SelectFirstWidget(false);
        if (this->dwReqTextField) SelectWidget(this->dwReqTextField,false);
        else if (auto no=GetWidget(TAG_NO,true)) {
            if (no->IsActive()) SelectWidget(no,false);
        }
    }""")
change("DROD/SelectPlayerScreen.cpp","bool CSelectPlayerScreen::bFirst = true;","bool CSelectPlayerScreen::bFirst = false;")
change("DROD/SelectPlayerScreen.cpp","dwTagNo = this->pPlayerBox->Display();","""this->pPlayerBox->SelectWidget(bEnable ? TAG_LIST_BOX : TAG_NEWPLAYER,false);
        dwTagNo = this->pPlayerBox->Display(false);""")
change("DROD/TitleScreen.cpp","if (this->pMenu->IsVisible())\n\t\t\t\tGoToScreen(SCR_None);","""if (this->pMenu->IsVisible()) {
                if (ShowYesNoMessage(MID_ReallyQuit)==TAG_YES) GoToScreen(SCR_None);
            }""")
change("DROD/LevelStartScreen.cpp","const WSTRING text = pCurrentGame->ExpandText(pEntrance->DescriptionText);",
       """WSTRING text = pCurrentGame->ExpandText(pEntrance->DescriptionText);
    if (pHold->dwHoldID==10002 || pHold->dwHoldID==10003) {
        const bool english=Language::GetLanguage()==Language::English;
        const WSTRING prompt=english ? WS("Please press any key to begin.") : WS("Нажмите любую клавишу, чтобы начать.");
        const auto pos=text.rfind(prompt);
        if (pos!=WSTRING::npos) text.replace(pos,prompt.size(),english ? WS("Press A to begin.") : WS("Нажмите A, чтобы начать."));
    }""")
change("DROD/TitleScreen.cpp","this->pMenu->ResetSelection();\n\tthis->pPlayMenu->ResetSelection();","// Preserve each menu's active row when returning from another screen.")
change("FrontEndLib/MenuWidget.cpp","if (wIndex == (UINT)this->nOnOption)","if (!bVal && wIndex == (UINT)this->nOnOption)")
change("FrontEndLib/MenuWidget.cpp","MenuFont eFont;","""if (this->nOnOption<0 && IsSelected()) {
        for (UINT i=0;i<options.size();++i)
            if (options[i]->bEnabled) { nOnOption=i; break; }
    }
    MenuFont eFont;""")
change("FrontEndLib/TabbedMenuWidget.h","UINT           GetSelectedTab() const", """SDL_Rect SelectedTabRect() const {
        int left=GetX();
        for (UINT i=0;i<wSelectedTab;++i) left+=tabWidths[i];
        return {left,GetY(),int(tabWidths[wSelectedTab]),int(tabHeight)};
    }
    UINT           GetSelectedTab() const""")
change(handler,"//Draw all changes made during this frame on screen.","""extern bool nxFocus(CEventHandlerWidget*);
        if (nxFocus(this->bDeactivate ? nullptr : this))
            g_pTheBM->UpdateRect(SDL_Rect{0,0,1024,768});
        //Draw all changes made during this frame on screen.""")
# Only time real presents. Include the surface upload in the timed path.
change("menu.inc","initialTitle = false;", "initialTitle = false; extern void nxStartDiagnostics(); nxStartDiagnostics();")
change("DROD/Main.cpp","\n\tDeinit();","\n\textern void nxStopDiagnostics(); nxStopDiagnostics();\n\tDeinit();")
screen="FrontEndLib/Screen.cpp"
# The Switch backend changes the EGL surface on a mode change only for
# resizable windows. Keep the engine in fullscreen without desktop flags.
raw=Path(screen).read_bytes()
for signature,body in (
    (b"bool CScreen::IsFullScreen()",b"return true;"),
    (b"void UpdateWindowSize (int ww, int wh)",b"NxDisplay::layout(ww,wh,CScreen::WindowTargetRect,CScreen::WindowScaleFactor);"),
):
    a=raw.index(b"{",raw.index(signature))+1
    raw=raw[:a]+b"\n    "+body+raw[raw.index(b"\n}",a):]
a=raw.index(b"\tif (tpitch == shadow->pitch")
b=raw.index(b"\tSDL_UnlockTexture(texture);",a)
Path(screen).write_bytes(raw[:a]+b"    NxDisplay::upload(shadow,rect,tpixels,tpitch);\n"+raw[b:])
change(screen,"void UpdateWindowSize (int ww, int wh)",'#include "../display.h"\nvoid UpdateWindowSize (int ww, int wh)')
change(screen,"SDL_RenderClear(renderer); // clear border, if any","""static NxDisplay::Output output;
    if (!output.sync(renderer,CScreen::WindowTargetRect,CScreen::WindowScaleFactor)) return;
    SDL_RenderClear(renderer); // clear border, if any""")
change(screen,"SDL_LockTexture(texture, NULL, &tpixels, &tpitch);",
       "if (SDL_LockTexture(texture, NULL, &tpixels, &tpitch)) return;")
change(screen,"SDL_LockTexture(texture, (rect.x", "if (SDL_LockTexture(texture, (rect.x")
change(screen,"? &rect : NULL, &tpixels, &tpitch);","? &rect : NULL, &tpixels, &tpitch)) return;")
change(screen,"void PresentFrame()","""extern bool nxDiagnostics;
static void nxPresentFrame(Uint64 begin);
void PresentFrame() { nxPresentFrame(nxDiagnostics ? SDL_GetPerformanceCounter() : 0); }
static void nxPresentFrame(Uint64 begin)""")
change(screen,"SDL_Texture* texture = GetWindowTexture(m_pWindow);",
       "const Uint64 begin=nxDiagnostics ? SDL_GetPerformanceCounter() : 0;\n    SDL_Texture* texture = GetWindowTexture(m_pWindow);")
change(screen,"\n\tPresentFrame();","\n\tnxPresentFrame(begin);")
change(screen,"SDL_RenderPresent(renderer);","""extern void nxDrawFocus(SDL_Renderer*,const SDL_Rect&);
    extern void nxDrawFPS(SDL_Renderer*,const SDL_Rect&);
    extern void nxPresented(Uint64);
    nxDrawFocus(renderer,CScreen::WindowTargetRect);
    if (nxDiagnostics) nxDrawFPS(renderer,CScreen::WindowTargetRect);
    SDL_RenderPresent(renderer);
    extern unsigned nxGameTicks();
    nxGameTicks();
    if (nxDiagnostics) nxPresented(begin);""")

# Leave the rolled edges of GameScreenParts clear, including the first baseline.
room="DROD/RoomScreen.cpp"
change(room,"X_SCROLL_LABEL = 13;", "X_SCROLL_LABEL = 17;")
change(room,"Y_SCROLL_LABEL = 211;", "Y_SCROLL_LABEL = 226;")
change(room,"Y_SCROLL_LABEL = 215;", "Y_SCROLL_LABEL = 226;")
change(room,"CX_SCROLL_LABEL = 132;", "CX_SCROLL_LABEL = 122;")
change(room,"CY_SCROLL_LABEL = 340;", "CY_SCROLL_LABEL = 304;")

# These modal loops bypass CEventHandlerWidget and normal gameplay polling.
game=Path("DROD/GameScreen.cpp")
change(game,"g_pTheDB->GetMessageText(MID_EscMenu)",'(Language::GetLanguage()==Language::English ? WS("B - Menu") : WS("B — меню"))')
change(game,"g_pTheDB->GetMessageText(MID_F1Help)",'(Language::GetLanguage()==Language::English ? WS("- Stats") : WS("− Статистика"))')
change(game,"//F1 -- help\n\t\t\tGotoHelpPage();","OpenStatsBox();")
change(game,"pStatsBox->SelectWidget(TAG_CHATINPUT, false);","pStatsBox->SelectWidget(TAG_OK, false);")
raw=game.read_bytes()
for name in ("HandleEventsForHoldExit", "HandleEventsForLevelExit"):
    start=raw.index(f"CGameScreen::{name}()".encode())
    end=raw.index(b"\n}",start)
    loop=raw.index(b"while (PollEvent(&event))",start,end)
    raw=raw[:loop]+b"extern void nxPollExitPad();\n\t\tnxPollExitPad();\n\t\t"+raw[loop:]
game.write_bytes(raw)
change("DROD/GameScreen.h","friend class CDrodScreenManager;",
       "friend class CDrodScreenManager;\n    friend bool nxTouch(CEventHandlerWidget*,int&,int&);")
with open(game,"a") as out:
    out.write('\n#include "../gesture.inc"\n')
for filename in ("settings.inc","movement.h","gesture.inc","input_gate.h","backup_settings.h"):
    shutil.copyfile(Path(__file__).with_name(filename),filename)
settings="DROD/SettingsScreen.cpp"
change(settings, "CSettingsScreen::CSettingsScreen()", '#include "../settings.inc"\nCSettingsScreen::CSettingsScreen()')
change(settings, "CY_TABBEDMENU, 4, CY_MENU_TAB", "CY_TABBEDMENU, 5, CY_MENU_TAB")
change(settings, "SetupKeymap2Tab(pTabbedMenu);", "SetupKeymap2Tab(pTabbedMenu);\n    NxSettings::build(pTabbedMenu);")
change(settings, "UpdateWidgetsFromPlayerData(this->pCurrentPlayer);", "NxSettings::begin(this);\n    UpdateWidgetsFromPlayerData(this->pCurrentPlayer);")
change(settings, "switch (dwTagNo) {\n\n\t\tcase TAG_ESCAPE:", """if ((dwTagNo>=NxSettings::first && dwTagNo<=NxSettings::reset) || (dwTagNo>=NxSettings::hints && dwTagNo<=NxSettings::copies)) {
        NxSettings::click(this,dwTagNo);
        return;
    }
    switch (dwTagNo) {

        case TAG_ESCAPE:""")
change(settings, "bool bCNetDetailsChanged = AreCNetDetailsChanged", "NxSettings::save();\n            bool bCNetDetailsChanged = AreCNetDetailsChanged")
change(game, "if (bLeftRoom)\n\t\t\t{\n\t\t\t\t//If light", """if (bLeftRoom)
            {
                extern void nxStopMovement(bool);
                nxStopMovement(true);
                //If light""")
change(game,"const int cmd_response = HandleEventsForPlayerDeath(CueEvents);",
       "extern void nxStopMovement(bool); nxStopMovement(false);\n        const int cmd_response = HandleEventsForPlayerDeath(CueEvents);")
change("FrontEndLib/DialogWidget.cpp","//Allow dialogs to appear during screen activation.",
       "extern void nxStopMovement(bool); nxStopMovement(false);\n    //Allow dialogs to appear during screen activation.")

# Switch audio. The engine already owns the SDL audio device and mixer lifetime.
change("DROD/Main.cpp", "g_pTheSound = (CSound*)new CDrodSound(bNoSound);", r"""
    bNoSound = bNoSound || CFiles::DoesFileExist((CFiles::GetResPath()+WS("/noaudio.flag")).c_str());
    g_pTheSound = (CSound*)new CDrodSound(bNoSound);
    int hz=0, channels=0;
    Uint16 format=0;
    if (bNoSound) fprintf(stderr,"audio disabled\n");
    else if (Mix_QuerySpec(&hz,&format,&channels))
        fprintf(stderr,"audio %s %d Hz %d channels\n",SDL_GetCurrentAudioDriver(),hz,channels);
    else fprintf(stderr,"audio unavailable %s\n",SDL_GetError());""")
import runpy
runpy.run_path(str(Path(__file__).with_name("file_dialog.py")), {"change": change})
runpy.run_path(str(Path(__file__).with_name("mixer_patch.py")), {"change": change})
# Separate file so legacy names never overwrite the profile or TSS playlists.
audio="DROD/DrodSound.cpp"
change(audio,"bool CDrodSound::GetSoundFilenames(",r"""
bool nxKddAudio(const char* section, const string& key, list<WSTRING>& paths) {
    extern bool isClassic();
    if (!isClassic()) return false;
    static CIniFile bank;
    static const bool ready=bank.Load((CFiles::GetResPath()+WS("/KDD-audio.ini")).c_str());
    return ready && bank.GetString(section,key.c_str(),paths) && !paths.empty();
}

bool CDrodSound::GetSoundFilenames(""")
for section in ('"Waves"', 'INISection::Songs'):
    old=f"return Files.GetGameProfileString({section}, strKeyName.c_str(), FilepathList);"
    change(audio,old,f"if (nxKddAudio({section},strKeyName,FilepathList)) return true;\n\t"+old)
change(room,"if (f.GetGameProfileString(INISection::Songs, style.c_str(), songlist))", """
    extern bool nxKddAudio(const char*,const string&,list<WSTRING>&);
    if (nxKddAudio(INISection::Songs,UnicodeToUTF8(style),songlist)) {
        g_pTheSound->CrossFadeSong(&songlist,fadeDuration);
    } else if (f.GetGameProfileString(INISection::Songs, style.c_str(), songlist))""")
# This chooser runs outside the normal screen/widget loop.
change("library.cpp","if(!SDL_WaitEventTimeout(&e,30)) continue;", """extern bool nxTouch(CEventHandlerWidget*,int&,int&);
        int tx,ty;
        if (nxTouch(nullptr,tx,ty)) {
            if (tapPlayer(tx,ty)) continue;
            const int hit=campaignAt(tx,ty,custom!=0);
            if (hit>=0) { selected=hit; return confirm(tx>=810); }
        }
        if(!SDL_WaitEventTimeout(&e,16)) continue;""")
change("library.cpp", "SDL_ShowCursor(SDL_ENABLE);", "SDL_ShowCursor(SDL_DISABLE);")
change("library.cpp","if (!title || !item || !small) return 0;",r"""if (!title || !item || !small) {
        fprintf(stderr,"chooser font failed %s\n",TTF_GetError());
        return 0;
    }""")
change("library.cpp","bool repaint=true;",r"""fprintf(stderr,"chooser images KDD %d/%d TSS %d/%d\n",
        !!backgrounds[0],!!logos[0],!!backgrounds[1],!!logos[1]);
    bool repaint=true;""")
change("menu.inc","const int choice = chooseCampaign(menuOnly);",r"""fprintf(stderr,"chooser start\n");
        const int choice = chooseCampaign(menuOnly);
        extern void nxEndChooser(); nxEndChooser();
        fprintf(stderr,"chooser selected %d\n",choice);""")
# Touch can re-enable SDL's cursor even without a mouse. Omit only the
# title and play menus' hover tips, keeping the controller hints and demos.
title_screen=Path("DROD/TitleScreen.cpp")
raw=title_screen.read_bytes()
start=raw.index(b"//Show tool tip for highlighted menu option.")
end=raw.index(b"//Go to demo screen after a map BG cycle.",start)
title_screen.write_bytes(raw[:start]+raw[end:])

# World maps are image widgets with no focusable children.
shutil.copyfile(Path(__file__).with_name("worldmap.inc"),"worldmap.inc")
map_header="DROD/WorldMapWidget.h"
map_source="DROD/WorldMapWidget.cpp"
change(map_header,"WorldMapIconUI icon;", "WorldMapIconUI icon;\n        bool selectable=false;")
change(map_header,"void SetCurrentGame(CCurrentGame *pCurrentGame);","""void SetCurrentGame(CCurrentGame *pCurrentGame);
    bool nxMapKey(SDL_Keycode key);
    SDL_Rect nxMapRect() const;""")
change(map_header,"std::vector<WorldMapIconUI> icons;", """struct Place {const WorldMapIconUI* icon; SDL_Rect rect;};
    std::vector<Place> nxPlaces;
    void nxPrepareMap();
    std::vector<WorldMapIconUI> icons;""")
change(map_source,"WorldMapImage image(icon);","WorldMapImage image(icon); image.selectable=clickable;")
change(map_source,"AddIcons(pCurrentGame);","AddIcons(pCurrentGame); nxPrepareMap();")
change(map_source,"this->icons.clear();","nxPlaces.clear(); this->icons.clear();")
change(map_source,"if (pIcon != this->pHighlightedIcon) {","if (!pIcon && SDL_ShowCursor(SDL_QUERY)==SDL_DISABLE) return;\n    if (pIcon != this->pHighlightedIcon) {")
with open(map_source,"a") as out:
    out.write('\n#include "../worldmap.inc"\n')

# Share the editor's undo, region snapshot and cut logic with Ctrl-C/Ctrl-X.
editor=Path("DROD/EditRoomScreen.cpp")
change("DROD/EditRoomScreen.h","virtual ~CEditRoomScreen();","""virtual ~CEditRoomScreen();
    void NxRegion(SDL_Keycode key,int ax,int ay,int x,int y);
    void CaptureRegion(bool cut,bool mouseDown);""")
raw=editor.read_bytes()
start=raw.index(b"g_pTheSound->PlaySoundEffect(SEID_POTION);",raw.index(b"case CMD_EXTRA_EDITOR_COPY:"))
end=raw.index(b"\n\t\t\t}",start)
body=raw[start:end].replace(b"nCommand == CMD_EXTRA_EDITOR_CUT",b"cut").replace(
    b"this->bAreaJustCopied = true;",b"this->bAreaJustCopied = mouseDown;")
assert b"EraseRegion();" in body and b"ReadyToPasteRegion();" in body
editor.write_bytes(raw[:start]+b"CaptureRegion(nCommand == CMD_EXTRA_EDITOR_CUT,true);"+raw[end:]
    +b"\nvoid CEditRoomScreen::CaptureRegion(bool cut,bool mouseDown) {\n"+body+b'\n}\n#include "../editor.inc"\n')
shutil.copyfile(Path(__file__).with_name("editor.inc"),"editor.inc")
change(editor,"#define AddObjectToMenu(o) pObjectMenu->AddObject((o), wItemX[o], wItemY[o], MenuDisplayTiles[o])",
"""extern bool isClassic();
static bool nxPaletteItem(UINT object) {
    if (!isClassic()) return true;
    for (UINT i=0;i<wItemX[object]*wItemY[object];++i) {
        const UINT image=MenuDisplayTiles[object][i];
        if (image!=TI_UNSPECIFIED && g_pTheBM->GetTileType(image)==TIT_Unspecified)
            return false;
    }
    return true;
}
#define AddObjectToMenu(o) do { if (nxPaletteItem(o)) pObjectMenu->AddObject((o), wItemX[o], wItemY[o], MenuDisplayTiles[o]); } while (false)""")
change(editor,"this->wLastEntranceSelected = NO_ENTRANCE;\n\t\tthis->obstacles.Init",
       """// The constructor can run before the first style's tiles are loaded.
        // Keep the current tool when returning from playtesting.
        if (isClassic()) PopulateItemMenus();
        this->wLastEntranceSelected = NO_ENTRANCE;
        this->obstacles.Init""")

# Keep SDL, the audio device and calendar timestamps on real time. Only
# DROD's elapsed-time calculations use the foreground clock.
for filename in ("session_clock.h","session_audio.h","session.inc"):
    shutil.copyfile(Path(__file__).with_name(filename),filename)
change("BackEndLib/SysTimer.cpp","UINT GetTicks()", "extern unsigned nxGameTicks();\nUINT GetTicks()")
change("BackEndLib/SysTimer.cpp","struct timeval tv;\n\tgettimeofday (&tv, NULL);\n\treturn tv.tv_sec * 1000 + tv.tv_usec / 1000;", "return nxGameTicks();")
for folder in ("DROD","FrontEndLib"):
    for source in Path(folder).glob("*.cpp"):
        raw=source.read_bytes()
        if b"SDL_GetTicks()" in raw:
            source.write_bytes(b"extern unsigned nxGameTicks();\n"+raw.replace(b"SDL_GetTicks()",b"nxGameTicks()"))
for name in ("capture.inc","gesture.inc","navigation.inc"):
    source=Path(name)
    source.write_bytes(source.read_bytes().replace(b"SDL_GetTicks()",b"nxGameTicks()"))
change(handler,"//Process one frame.", """// Process focus changes before touch, key repeat and animation.
        extern unsigned nxServiceSession(bool);
        const unsigned nxSerial=nxServiceSession(true);
        if (nxSerial!=nxLastWake) {
            nxLastWake=nxSerial;
            StopKeyRepeating();
            StopMouseRepeating();
            RequestPaint();
        }
        //Process one frame.""")
change(handler,"while (!this->bDeactivate)","unsigned nxLastWake=0;\n    while (!this->bDeactivate)")
change(handler,"if (!this->bDeactivate)\n\t\t\tActivate_HandleBetweenEvents();",
       """// PollEvent itself may have received a focus notification.
        if (!this->bDeactivate && nxServiceSession(false)!=nxLastWake) continue;
        if (!this->bDeactivate)
            Activate_HandleBetweenEvents();""")
change(handler,"if (!SDL_PollEvent(event))","""extern bool nxDiscardInterruptedInput(Uint32);
    if (!SDL_PollEvent(event) || nxDiscardInterruptedInput(event->type))""")
change("library.cpp","if(repaint) {","""extern unsigned nxServiceSession(bool);
        static unsigned lastWake=0;
        const unsigned wake=nxServiceSession(true);
        if (wake!=lastWake) { lastWake=wake; repaint=true; }
        if(repaint) {""")
change("library.cpp","if(!SDL_WaitEventTimeout(&e,16)) continue;", """extern bool nxDiscardInterruptedInput(Uint32);
        if(!SDL_WaitEventTimeout(&e,16) || nxDiscardInterruptedInput(e.type)) continue;""")
change(main,"nxStopDiagnostics();\n\tDeinit();","nxStopDiagnostics();\n    extern void nxStopSession(); nxStopSession();\n\tDeinit();")
