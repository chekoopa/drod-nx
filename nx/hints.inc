extern bool nxEnglish;
#define NXW(ru,en) (nxEnglish ? WS(en) : WS(ru))
#include "movement.h"
#include <map>

extern Movement nxMotion;
const char* nxKey(Movement::Action action) {
    static const char* const names[]={"A","X","Y","L","R","ZL","ZR"};
    return names[nxMotion.buttons[action]];
}

// Message IDs in the prepared KDD and TSS databases, both key layouts.
const WCHAR* nxTutorial(UINT id,UINT* length) {
    if (!((id>=5300 && id<=8224) || (id>=10607 && id<=10685))) return nullptr;
    auto key=[](Movement::Action a){return UTF8ToUnicode(nxKey(a));};
    WSTRING s;
    switch (id) {
        case 5344: s=key(Movement::Undo)+NXW(" отменяет последний ход, даже если ты погиб.", " undoes a move, even after you die."); break;
        case 5355: s=NXW("Когда тебе это надоест, нажми ", "Press ")+key(Movement::Restart)+NXW(", чтобы вернуться к контрольной точке X.", " to return to checkpoint X."); break;
        case 5434: s=NXW("Для движения используй левый стик или крестовину.", "Move with the left stick or D-pad."); break;
        case 5435: s=NXW("Для поворота используй ", "Turn with ")+key(Movement::Left)+NXW(" и ", " and ")+key(Movement::Right)+WS("."); break;
        case 5496: case 5499: case 5502:
            s=NXW("Чтобы сбросить головоломку, выйди из комнаты или нажми ", "Leave the room to reset the puzzle, or press ")+key(Movement::Restart)+WS("."); break;
        case 5503: s=NXW("Нажми ", "Press ")+key(Movement::Wait)+NXW(", чтобы пропустить ход.", " to wait."); break;
        case 5538: s=NXW("(Нажми ", "(Press ")+key(Movement::Restart)+NXW(", чтобы начать комнату заново.)", " to restart the room.)"); break;
        case 5602: s=NXW("Чтобы вернуться в прошлое, наклони правый стик вниз.", "Tilt the right stick down to go back in time."); break;
        case 5886: s=NXW("Встань в нужное место и наклони правый стик вверх, чтобы позвать А1.", "Stand in position and tilt the right stick up to call A1."); break;
        case 6412: s=NXW("Нажми ", "Press ")+key(Movement::Wait)+NXW(", чтобы переключить плитку.", " to toggle the tile."); break;
        case 6487: s=NXW("Правый стик вверх — бросить дротик. Дротики летят после хода чудовищ и проходят сквозь стрелки. Чудовища их не видят.", "Tilt the right stick up to throw a dart. Darts move after monsters and pass through arrows. Monsters cannot see them."); break;
        case 6524: s=NXW("Наклони правый стик вверх, чтобы отметить участок 3×3 для раскопок.", "Tilt the right stick up to mark a 3x3 area for digging."); break;
        case 6533: s=NXW("Наклони правый стик вверх, чтобы отметить клетку для постройки стены.", "Tilt the right stick up to mark a wall tile."); break;
        case 6680: case 6747: s=NXW("Рядом с кристаллом резонатора наклони правый стик вверх, чтобы задействовать камертон времени.", "Stand near a resonator crystal and tilt the right stick up to use the time fork."); break;
        case 6701: s=key(Movement::Left)+NXW(" и ", " and ")+key(Movement::Right)+NXW(" меняют тип постройки. Наклони правый стик вверх, чтобы поставить метку.", " change what you build. Tilt the right stick up to mark a tile."); break;
        case 6725: s=NXW("Прицелься и наклони правый стик вверх, чтобы выстрелить из лучемёта.", "Aim and tilt the right stick up to fire the beam."); break;
        case 7827: s=NXW("Наклони правый стик вверх, чтобы зазвучал камертон времени.", "Tilt the right stick up to sound the time fork."); break;
        case 7971: s=NXW("Наклони правый стик вверх, чтобы увидеть другой вариант картины с иной палитрой и настроением.", "Tilt the right stick up to see the picture in a different palette."); break;
        case 8053: s=NXW("Наклони правый стик вверх, чтобы установить бомбу. Через несколько ходов она взорвётся.", "Tilt the right stick up to plant a bomb. It will explode in a few turns."); break;
        case 8059: s=NXW("На пустой клетке наклони правый стик вверх, чтобы поставить стрелку. Повторяй, чтобы сменить её тип или вернуть стрелку в запас.", "Tilt the right stick up on an empty tile to place an arrow. Repeat to rotate or retrieve it."); break;
        case 8167: case 10649:
            s=NXW("Ходи левым стиком или крестовиной.", "Move with the left stick or D-pad."); break;
        case 10607: case 8103:
            s=NXW("Наклони левый стик или нажми на крестовину.", "Tilt the left stick or press the D-pad."); break;
        case 10608: case 10650: case 8104: case 8168:
            if (nxMotion.mode==Movement::Hybrid)
                s=NXW("Удерживай направление и ", "Hold a direction and ")+key(Movement::Repeat)+NXW(", чтобы идти без остановки.", " to keep walking.");
            else if (nxMotion.mode==Movement::Auto)
                s=NXW("Держи левый стик в нужную сторону, чтобы идти. Отпусти, чтобы остановиться.", "Hold the left stick to walk. Release it to stop.");
            else s=NXW("Наклони левый стик для шага. Перед следующим шагом верни его в центр.", "Tilt the left stick to step. Let it return to center before your next step.");
            break;
        case 8107: case 8171: s=NXW("Чтобы выйти из обучения, нажми B.", "Press B to leave the tutorial."); break;
        case 10612: case 10654: case 8109: case 8173:
            s=key(Movement::Left)+NXW(" поворачивает меч против часовой стрелки, ", " turns the sword counterclockwise, ")+key(Movement::Right)+NXW(" — по часовой.", " clockwise."); break;
        case 10618: case 10660: case 8115: case 8179:
            s=NXW("Наклони левый стик по диагонали или нажми сразу два направления на крестовине.", "Tilt the left stick diagonally or press two directions together on the D-pad."); break;
        case 10639: case 10681: case 8117: case 8181:
            s=NXW("Чтобы пропустить ход, нажми ", "To wait, press ")+key(Movement::Wait)+WS("."); break;
        case 10640: case 10685: case 8118: case 8186:
            s=NXW("Застряли? Нажмите ", "Stuck? Press ")+key(Movement::Restart)+NXW(", чтобы начать комнату заново со входа.", " to restart from the entrance."); break;
        case 10642: case 10683: case 8120: case 8184:
            s=key(Movement::Restart)+NXW(" вернёт вас к последней точке сохранения. Нажимайте ещё раз, чтобы вернуться к предыдущим точкам, а затем ко входу.", " takes you back to the last checkpoint. Press again to go back further, all the way to the entrance."); break;
        case 10643: case 10682: case 8121: case 8183:
            s=key(Movement::Undo)+NXW(" отменяет последний ход. Так можно исправить ошибку и даже избежать гибели.", " undoes your last move, even after you die."); break;
        case 8125: case 8210:
            s=NXW("Нажмите на левый стик, чтобы повторить последний ход в обратном направлении. Повторяйте нажатия, чтобы отбиваться от врагов.", "Click the left stick to reverse your last step. Repeat to fight off enemies."); break;
        case 8148: case 8220: s=NXW("…нажми на правый стик, чтобы пропустить разговор.", "Click the right stick to skip speech."); break;
        case 10636: case 10678: case 8150: case 8224:
            s=NXW("Нажмите минус (−), чтобы посмотреть статистику комнаты и уровня.", "Press Minus to see room and level statistics."); break;
        case 10635: case 10679: case 8151: case 8223:
            s=NXW("На карте слева внизу видны комнаты уровня, в которых вы уже побывали. Текущая комната выделена.", "The map at the lower left shows the rooms you have visited. Your current room is highlighted."); break;
        case 8152: case 8222: s=NXW("Знакомые опасности. Здесь можно изучить чудовищ и устройство подземелья. Нажмите B, чтобы вернуться в меню.", "Explore the dungeon and its monsters here. Press B to return to the menu."); break;
        default: return nullptr;
    }
    static std::map<UINT,WSTRING> messages;
    auto& value=messages[id];
    value=s;
    if (length) *length=value.size();
    return value.c_str();
}

static int nxContext=0;
bool nxEditingRoom() { return nxContext==SCR_EditRoom; }
static constexpr int nxGuideContext=-2;
void nxExitHints() {nxContext=SCR_WinStart;}

static void nxDrawHints(SDL_Renderer* renderer,const SDL_Rect& view) {
    if (!nxContext || !nxMotion.hints || view.x<view.h/6 || !TTF_WasInit()) return;
    static SDL_Texture* strips[2]={};
    static SDL_Renderer* owner=nullptr;
    static int last=0;
    static ControllerConfig config;
    if (owner!=renderer || last!=nxContext || config.mode!=nxMotion.mode || config.swipe!=nxMotion.swipe ||
            !std::equal(config.buttons,config.buttons+Movement::Count,nxMotion.buttons)) {
        const auto path=UnicodeToUTF8(CFiles::GetResPath()+WS("/Fonts/times.ttf"));
        Font font(TTF_OpenFont(path.c_str(),22),TTF_CloseFont);
        Font bold(TTF_OpenFont(path.c_str(),25),TTF_CloseFont);
        if (!font || !bold) return;
        TTF_SetFontStyle(bold.get(),TTF_STYLE_BOLD);
        for (int i=0;i<2;++i) {
            if (owner==renderer && strips[i]) SDL_DestroyTexture(strips[i]);
            strips[i]=nullptr;
            if (i && (nxContext==SCR_WinStart || nxContext==SCR_LevelStart)) continue;
            auto panel=SDL_CreateRGBSurfaceWithFormat(0,160,720,32,SDL_PIXELFORMAT_ARGB8888);
            if (!panel) continue;
            SDL_FillRect(panel,nullptr,0xff10151b);
            auto text=[&](TTF_Font* f,const char* str,int y,SDL_Color color) {
                auto img=TTF_RenderUTF8_Blended(f,str,color);
                if (!img) return;
                int width=std::min(146,img->w);
                SDL_Rect box{(160-width)/2,y,width,img->h*width/img->w};
                SDL_BlitScaled(img,nullptr,panel,&box);
                SDL_FreeSurface(img);
            };
            const bool gestures=nxContext==SCR_Game && nxMotion.swipe;
            if (gestures) {
                SDL_Rect header{0,0,160,119};
                SDL_FillRect(panel,&header,0xff1a3037);
                text(font.get(),(nxEnglish ? "Tap" : "Касание"),12,{240,238,222,255});
                text(bold.get(),i?(nxEnglish ? "Turn right" : "Меч вправо"):(nxEnglish ? "Turn left" : "Меч влево"),40,{255,199,83,255});
                text(font.get(),(nxEnglish ? "Swipe to step" : "Свайп — шаг"),81,{240,238,222,255});
            }
            auto row=[&](int y,const char* key,const char* label) {
                if (gestures) y=120+y*5/6;
                text(bold.get(),key,y-32,{255,199,83,255});
                text(font.get(),label,y+1,{240,238,222,255});
            };
            // Linux KDD's tomnr.ttf lacks U+2212 and the four arrow glyphs.
            const char* minus=nxEnglish ? "Minus" : "−";
            const char* vertical=nxEnglish ? "Up / Down" : "↑ / ↓";
            const char* horizontal=nxEnglish ? "Left / Right" : "← / →";
            if (nxContext==SCR_Game) {
                if (!i) {
                    row(90,(nxEnglish ? "Stick" : "Стик"),(nxEnglish ? "Move" : "Ход"));
                    if (nxMotion.mode!=Movement::Single) row(198,nxKey(Movement::Step),(nxEnglish ? "Extra step" : "Ещё шаг"));
                    if (nxMotion.mode==Movement::Hybrid) row(306,nxKey(Movement::Repeat),(nxEnglish ? "Repeat" : "Автоповтор"));
                    row(414,nxKey(Movement::Left),(nxEnglish ? "Turn left" : "Меч влево"));
                    if (gestures) row(522,"R3",(nxEnglish ? "Skip speech" : "Пропуск речи"));
                    else row(522,nxKey(Movement::Right),(nxEnglish ? "Turn right" : "Меч вправо"));
                    row(630,"L3",(nxEnglish ? "Backstep" : "Ход обратно"));
                } else {
                    row(90,nxKey(Movement::Wait),(nxEnglish ? "Wait" : "Ждать"));
                    row(198,nxKey(Movement::Undo),(nxEnglish ? "Undo" : "Отмена хода"));
                    row(306,nxKey(Movement::Restart),(nxEnglish ? "Restart" : "Заново"));
                    if (gestures) row(414,nxKey(Movement::Right),(nxEnglish ? "Turn right" : "Меч вправо"));
                    else row(414,"R3",(nxEnglish ? "Skip speech" : "Пропуск речи"));
                    row(522,minus,(nxEnglish ? "Stats" : "Статистика"));
                    row(630,"B / +",(nxEnglish ? "Menu" : "Меню"));
                }
            } else if (nxContext==SCR_Demo) {
                if (i) {
                    row(165,"A",(nxEnglish ? "Pause" : "Пауза"));
                    row(295,"X",(nxEnglish ? "Go to turn" : "К ходу"));
                    row(425,"Y",(nxEnglish ? "Steady pace" : "Ровный темп"));
                    row(555,"B",(nxEnglish ? "Exit" : "Выход"));
                } else {
                    row(230,vertical,(nxEnglish ? "Speed" : "Скорость"));
                    row(360,horizontal,(nxEnglish ? "Step" : "По ходам"));
                    row(490,"L / R",(nxEnglish ? "Step" : "По ходам"));
                }
            } else if (nxContext==SCR_Browser) {
                if (i) {
                    row(165,"A",(nxEnglish ? "Open" : "Открыть"));
                    row(295,"B",(nxEnglish ? "Exit" : "Выход"));
                    row(425,"L / R",(nxEnglish ? "Pages" : "Страницы"));
                    row(555,minus,(nxEnglish ? "Guide" : "Памятка"));
                } else {
                    row(230,"Y / X",(nxEnglish ? "Links" : "Ссылки"));
                    row(360,vertical,(nxEnglish ? "Scroll" : "Прокрутка"));
                    row(490,horizontal,(nxEnglish ? "History" : "История"));
                }
            } else if (nxContext==SCR_WorldMap) {
                if (i) {
                    row(295,"A",(nxEnglish ? "Go" : "Перейти"));
                    row(425,"B",(nxEnglish ? "Back" : "Назад"));
                } else {
                    row(295,(nxEnglish ? "Stick" : "Стик"),(nxEnglish ? "Select" : "Выбор"));
                    row(425,"L / R",(nxEnglish ? "Cycle" : "По очереди"));
                }
            } else if (nxContext==SCR_WinStart || nxContext==SCR_LevelStart) {
                row(360,"A",(nxEnglish ? "Continue" : "Дальше"));
            } else if (nxContext==SCR_EditRoom) {
                if (i) {
                    row(90,"ZR / ZL",(nxEnglish ? "Draw / erase" : "Рис. / стереть"));
                    row(198,"ZR + X",(nxEnglish ? "Copy" : "Копировать"));
                    row(306,"ZR + Y",(nxEnglish ? "Cut" : "Вырезать"));
                    row(414,"+",(nxEnglish ? "Paste again" : "Вставить ещё"));
                    row(522,minus,(nxEnglish ? "Test room" : "Тест комнаты"));
                    row(630,"B",(nxEnglish ? "Back" : "Назад"));
                } else {
                    row(90,"L / R",(nxEnglish ? "Rotate" : "Поворот"));
                    row(198,"L3 / R3",(nxEnglish ? "Undo / redo" : "Отм. / повт."));
                    row(306,(nxEnglish ? "Stick" : "Стик"),(nxEnglish ? "Select" : "Выбор"));
                    row(414,"Y / X",(nxEnglish ? "Prev / next" : "Пред. / след."));
                    row(522,(nxEnglish ? "Right stick" : "Прав. стик"),(nxEnglish ? "Pointer" : "Указатель"));
                    row(630,"A",(nxEnglish ? "Select" : "Выбрать"));
                }
            } else if (i) {
                if (nxContext==SCR_EditSelect) row(165,minus,(nxEnglish ? "Editor" : "Редактор"));
                row(295,"A",(nxEnglish ? "Select" : "Выбрать"));
                row(425,"B",(nxEnglish ? "Back" : "Назад"));
                row(555,"ZR / ZL",(nxEnglish ? "Left / right" : "ЛКМ / ПКМ"));
            } else {
                if (nxContext==SCR_EditSelect) row(165,"L3 / R3",(nxEnglish ? "Stats" : "Статистика"));
                row(295,(nxEnglish ? "Stick" : "Стик"),(nxEnglish ? "Select" : "Выбор"));
                if (nxContext==SCR_Settings) row(165,"L / R",(nxEnglish ? "Tabs" : "Вкладки"));
                if (nxContext==nxGuideContext) row(165,"L / R",(nxEnglish ? "Pages" : "Страницы"));
                row(425,"Y / X",(nxEnglish ? "Prev / next" : "Пред. / след."));
                row(555,(nxEnglish ? "Right stick" : "Прав. стик"),(nxEnglish ? "Pointer" : "Указатель"));
            }
            strips[i]=SDL_CreateTextureFromSurface(renderer,panel);
            SDL_FreeSurface(panel);
        }
        owner=renderer;
        last=nxContext;
        config=nxMotion;
    }
    for (int i=0;i<2;++i) {
        SDL_Rect dest{i?view.x+view.w:0,view.y,view.x,view.h};
        if (strips[i]) SDL_RenderCopy(renderer,strips[i],nullptr,&dest);
    }
}
#undef NXW
