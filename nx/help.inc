extern bool nxEnglish;
#define NXW(ru,en) (nxEnglish ? WS(en) : WS(ru))
// Included by BrowserScreen.cpp on Switch. Keep normal HTML navigation
// whenever the requested manual page could be loaded.
#include "movement.h"
extern Movement nxMotion;
extern const char* nxKey(Movement::Action);

namespace {
enum Guide { Basics, Controls, Touch, Rooms, Saves, Options, GuideCount };
}

void CBrowserScreen::DisplayManual(bool show) {
    linkTag=0;
    pBrowser->Show(show);
    for (int i=0;i<3;++i) {
        guideHead[i]->Show(!show);
        guideBody[i]->Show(!show);
    }
    if (show) UpdateWidgets();
    else ShowGuide();
    RequestPaint();
}

SDL_Rect CBrowserScreen::HelpFocus() {
    if (!linkTag) return {};
    auto link=static_cast<CHyperLinkWidget*>(pHTML->GetWidget(linkTag));
    if (!link) return {};
    SDL_Rect r,clip;
    link->GetRect(r);
    r.y+=pHTML->HelpOffset();
    pBrowser->GetChildClippingRect(clip);
    if (r.y<clip.y || r.y+r.h>clip.y+clip.h) return {};
    const int indent=link->GetFirstIndent(),end=link->GetLastWidth();
    if (r.h<35 && end>indent) {
        r.x+=indent;
        r.w=end-indent;
    }
    return r;
}

bool CBrowserScreen::HelpKey(SDL_Keycode key) {
    if (!HasManual()) {
        if (key==SDLK_ESCAPE && manualLoaded) { DisplayManual(true); return true; }
        if (key==SDLK_F13 || key==SDLK_F14) return TurnGuide(key==SDLK_F13 ? -1 : 1);
        return false;
    }
    switch (key) {
    case SDLK_F17: DisplayManual(false); return true;
    case SDLK_LEFT: case SDLK_RIGHT:
        OnClick(key==SDLK_LEFT ? TAG_BACK_BUTTON : TAG_FORWARD_BUTTON);
        return true;
    case SDLK_RETURN:
        if (HelpFocus().w) { OnClick(linkTag); return true; }
        // With no selection, A selects the first visible link.
        // fall through
    case SDLK_F15: case SDLK_F16: {
        const bool next=key!=SDLK_F15;
        SDL_Rect clip;
        pBrowser->GetChildClippingRect(clip);
        const int offset=pHTML->HelpOffset();
        UINT candidate=0;
        for (UINT tag=TAG_HYPERLINK_START;auto link=pHTML->GetWidget(tag);++tag) {
            const int y=link->GetY()+offset;
            if (next && (linkTag ? tag>linkTag : y>=clip.y)) { candidate=tag; break; }
            if (!next && (linkTag ? tag<linkTag : y<clip.y+clip.h)) candidate=tag;
        }
        if (!candidate) return true;
        linkTag=candidate;
        if (!HelpFocus().w) {
            auto link=pHTML->GetWidget(linkTag);
            pBrowser->CenterOn(0,link->GetY()-pHTML->GetY());
        }
        break;
    }
    case SDLK_UP: pHTML->ScrollUp(); break;
    case SDLK_DOWN: pHTML->ScrollDown(); break;
    case SDLK_F13: pHTML->ScrollUpPage(); break;
    case SDLK_F14: pHTML->ScrollDownPage(); break;
    default: return false;
    }
    if (!HelpFocus().w) linkTag=0;
    RequestPaint();
    return true;
}

void CBrowserScreen::ShowGuide() {
    guidePage=Basics;
    if (m_wstrPageToLoad==WS("settings.html")) guidePage=Options;
    if (m_wstrPageToLoad==WS("quickstart.html")) guidePage=Controls;
    if (m_wstrPageToLoad==WS("advice.html")) guidePage=Rooms;
    if (m_wstrPageToLoad==WS("restore.html") || m_wstrPageToLoad==WS("holdselect.html"))
        guidePage=Saves;
    GetWidget(TAG_BACK_BUTTON)->Enable();
    GetWidget(TAG_FORWARD_BUTTON)->Enable();
    SelectWidget(TAG_FORWARD_BUTTON,false);
    TurnGuide(0);
}

bool CBrowserScreen::TurnGuide(int direction) {
    if (pBrowser->IsVisible()) return false;
    guidePage=(guidePage+GuideCount+direction)%GuideCount;
    auto key=[](Movement::Action a){ return UTF8ToUnicode(nxKey(a)); };
    auto section=[&](int i,const WCHAR* title,const WSTRING& text) {
        guideHead[i]->SetText(title);
        guideBody[i]->SetText(text.c_str());
    };
    switch (guidePage) {
    case Basics:
        pTitle->SetText(NXW("Как играть", "How to play"));
        section(0,NXW("Зачистите комнату", "Clear the room"),
            NXW("Уничтожьте всех врагов, чтобы открыть зелёные двери. Встаньте так, чтобы между вами и тараканом был меч. Пропустите ход, и таракан сам пойдёт на лезвие.", "Defeat every monster to open the green doors. Keep your sword between you and a roach. Wait and let it walk onto the blade."));
        section(1,NXW("Один ход за раз", "One turn at a time"),
            NXW("Шаг, поворот меча и ожидание занимают по одному ходу. После вас ходят чудовища. Пока вы обдумываете следующий шаг, время стоит.", "A step, a turn of the sword or a wait takes one turn. Monsters move after you. Take as long as you like to plan."));
        section(2,NXW("Если ошиблись", "Made a mistake?"),
            key(Movement::Undo)+NXW(" отменяет ход даже после гибели. Кнопка ", " undoes a move even after you die. ")+key(Movement::Restart)+
            NXW(" возвращает к контрольной точке или ко входу в комнату. Попробуйте подойти к задаче с другой стороны.", " returns you to a checkpoint or the entrance. Try a different approach."));
        break;
    case Controls:
        pTitle->SetText(NXW("Управление в комнате", "Room controls"));
        section(0,NXW("Передвижение", "Movement"),
            WSTRING(NXW("Левый стик или крестовина задают одно из восьми направлений. ", "Move in eight directions with the left stick or D-pad. "))+
            (nxMotion.mode==Movement::Single ? WSTRING(NXW("Для следующего шага отпустите направление и нажмите снова.", "Release the direction before taking another step.")) :
             nxMotion.mode==Movement::Auto ? NXW("Удерживайте направление для повтора. Ещё один шаг вручную — ", "Hold a direction to repeat. For one extra step press ")+key(Movement::Step)+WS(".") :
             NXW("Удерживайте направление и нажмите ", "Hold a direction and press ")+key(Movement::Step)+NXW(" для ещё одного шага. Для повтора удерживайте ", " for an extra step. To keep moving hold ")+key(Movement::Repeat)+WS(".")));
        section(1,NXW("Меч и ожидание", "Sword and waiting"),
            key(Movement::Left)+NXW(" поворачивает меч против часовой стрелки, ", " turns the sword counterclockwise, ")+key(Movement::Right)+
            NXW(" — по часовой. Чтобы остаться на месте и дать чудовищам сделать ход, нажмите ", " clockwise. To wait while monsters move, press ")+key(Movement::Wait)+WS("."));
        section(2,NXW("Остальные команды", "Other commands"),
            NXW("«−» — статистика, B или «+» — меню. Правый стик вверх — особая команда, вниз — смена клона, влево — повторы, вправо — начать или завершить запись. Нажатие пропускает речь.", "Minus shows stats. B or Plus opens the menu. Tilt the right stick up for the special command, down to switch clones, left for demos or right to toggle recording. Click to skip speech."));
        break;
    case Touch:
        pTitle->SetText(NXW("Сенсорный экран", "Touch screen"));
        section(0,NXW("Осмотр без хода", "Inspect without moving"),
            NXW("Коснитесь клетки в комнате, чтобы узнать, что на ней находится. Попробуйте коснуться жёлтой двери или диска, чтобы увидеть связанные с ними клетки.", "Tap a tile to inspect it. Tap a yellow door or orb to see which tiles are connected."));
        section(1,NXW("Шаг свайпом", "Swipe to step"),
            NXW("Включите «Шаг свайпом» в настройках Nintendo Switch. Проведите пальцем по комнате или по боковому полю в одном из восьми направлений. Один жест даёт один шаг.", "Enable Swipe to step in Nintendo Switch settings. Swipe on the room or either side panel in any of eight directions. Each swipe takes one step."));
        section(2,NXW("Поворот касанием", "Tap to turn"),
            NXW("При включённых свайпах коротко коснитесь левого поля для поворота против часовой стрелки или правого для поворота по часовой. Жесты работают и при скрытых подсказках.", "With swipes enabled, tap the left panel to turn counterclockwise or the right one to turn clockwise. This works even with hints hidden."));
        break;
    case Rooms:
        pTitle->SetText(NXW("Двери и ловушки", "Doors and traps"));
        section(0,NXW("Диски и плиты", "Orbs and plates"),
            NXW("Ударьте мечом по диску или наступите на нажимную плиту. Одна и та же ловушка может открыть одни жёлтые двери и закрыть другие. Сначала проверьте связи касанием.", "Strike an orb or step on a pressure plate. It may open some yellow doors and close others. Tap to check the connections first."));
        section(1,NXW("Люки", "Trapdoors"),
            NXW("Когда вы сходите с люка с мечом в руке, пол проваливается. Наметьте путь обратно до первого шага. Чтобы открыть красные двери, обрушьте все люки в комнате.", "As you leave a trapdoor with your sword drawn, the floor falls away. Plan your return route first. Drop every trapdoor in the room to open the red doors."));
        section(2,NXW("Путь к выходу", "Finding the exit"),
            NXW("Синие двери зависят от зачистки уровня. Если путь закрыт, посмотрите на карту и проверьте соседние комнаты. Иногда проще войти с другой стороны.", "Blue doors depend on level completion. Check the map for rooms you missed. Sometimes another entrance makes a room much easier."));
        break;
    case Saves:
        pTitle->SetText(NXW("Кампании и сохранения", "Holds and saves"));
        section(0,NXW("Продолжить игру", "Continue playing"),
            NXW("Сначала проверьте имя игрока и выбранную кампанию. Чтобы вернуться к партии, откройте «Начать игру» и выберите продолжение. Выходите из игры через главное меню.", "Check the current player and hold. Open the play menu and choose Continue to resume. Quit through the main menu."));
        section(1,NXW("Загрузить игру", "Restore a game"),
            NXW("Выберите уровень в списке, затем комнату на карте. Кнопка «Вход в комнату» вернёт к началу комнаты. «Макс. прогресс» поможет найти самое далёкое сохранение.", "Select a level and then a room on the map. Room Start takes you to the entrance. Furthest Save finds your most advanced position."));
        section(2,NXW("Выбор в меню", "Navigating menus"),
            NXW("Левый стик перемещает рамку. Если выбор остался внутри списка или карты, нажмите X или Y, чтобы перейти к соседнему элементу. A подтверждает выбор, B возвращает назад.", "Move the highlight with the left stick. Press X or Y to leave a list or map and select another control. A confirms and B goes back."));
        break;
    case Options:
        pTitle->SetText(NXW("Настройки Nintendo Switch", "Nintendo Switch settings"));
        section(0,NXW("Вкладки", "Tabs"),
            NXW("В настройках нажимайте L и R для смены вкладки. На вкладке Nintendo Switch в левой колонке кнопка A перебирает значения. Ползунки меняются влево и вправо.", "Switch tabs with L and R. On the Nintendo Switch tab, press A to cycle through values. Use left and right for sliders."));
        section(1,NXW("Назначения кнопок", "Button assignments"),
            NXW("В правой колонке выберите действие кнопкой A, затем выберите второе для обмена. Повторный выбор первого отменяет обмен. Кнопки в меню остаются прежними.", "Select an action with A, then select another to swap their buttons. Select the same action twice to cancel. Menu controls stay the same."));
        section(2,NXW("Сохранить изменения", "Save changes"),
            NXW("Нажмите «ОК», чтобы применить изменения, или B, чтобы их отменить. Настройки Nintendo Switch общие для всех игроков. Имя игрока можно изменить кнопкой A в поле имени.", "Press OK to apply changes or B to cancel. Switch settings are shared by all players. Press A in the name field to rename a player."));
        break;
    }
    const auto status=UTF8ToUnicode("L / R     "+std::to_string(guidePage+1)+" / "+std::to_string(GuideCount)+(nxEnglish ? "     B - Back" : "     B — назад"));
    pStatus->SetText(status.c_str());
    RequestPaint();
    return true;
}
#undef NXW
