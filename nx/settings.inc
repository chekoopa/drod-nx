extern bool nxEnglish;
#define NXW(ru,en) (nxEnglish ? WS(en) : WS(ru))
#include "movement.h"
#include "backup_settings.h"

BackupSettings nxReadBackupSettings() {
    std::string frequency,copies;
    CFiles::GetGameProfileString("Backups","Frequency",frequency);
    CFiles::GetGameProfileString("Backups","Copies",copies);
    return BackupSettings::parse(frequency,copies);
}

Movement nxMotion;
void readMovementSettings(Movement& m) {
    auto setting = [](const char* key) {
        std::string value;
        CFiles::GetGameProfileString("JoyCon",key,value);
        return value;
    };
    auto ms = [&](const char* key, unsigned fallback) {
        const auto text=setting(key);
        if (text.empty() || text.size()>4 || text.find_first_not_of("0123456789")!=std::string::npos)
            return fallback;
        const unsigned n=std::atoi(text.c_str());
        return n>=80 && n<=2000 ? n : fallback;
    };
    const auto mode=setting("Mode");
    if (mode=="single") m.mode=Movement::Single;
    if (mode=="auto") m.mode=Movement::Auto;
    m.delay=ms("DelayMs",m.delay);
    m.interval=ms("IntervalMs",m.interval);
    auto choice=[&](const char* key) {
        const auto value=setting(key);
        return value=="0" ? 0u : value=="2" ? 2u : 1u;
    };
    m.sensitivity=choice("Sensitivity");
    m.diagonals=choice("Diagonals");
    m.stopAtRoom=setting("StopAtRoom")!="0";
    m.hints=setting("Hints")!="0";
    m.swipe=setting("Swipe")=="1";
    m.bind(setting("Buttons").c_str());
}

namespace NxSettings {
    constexpr UINT tab=4, first=7100, binding=first+6, reset=binding+Movement::Count, hint=reset+1, hints=reset+2;
    constexpr UINT swipe=hints+1, frequency=swipe+1, copies=frequency+1;
    BackupSettings backup;
    ControllerConfig draft;
    int pending=-1;

    void save() {
        static_cast<ControllerConfig&>(nxMotion)=draft;
        nxMotion.stop();
        CFiles files;
        files.WriteGameProfileString("Backups","Frequency",BackupSettings::key(backup.frequency));
        files.WriteGameProfileString("Backups","Copies",backup.keep==1?"1":"2");
        auto put=[&](const char* key,const std::string& value) {
            files.WriteGameProfileString("JoyCon",key,value.c_str());
        };
        put("Mode",draft.mode==Movement::Hybrid?"hybrid":draft.mode==Movement::Auto?"auto":"single");
        put("DelayMs",std::to_string(draft.delay));
        put("IntervalMs",std::to_string(draft.interval));
        put("Sensitivity",std::to_string(draft.sensitivity));
        put("Diagonals",std::to_string(draft.diagonals));
        put("StopAtRoom",draft.stopAtRoom?"1":"0");
        put("Hints",draft.hints?"1":"0");
        put("Swipe",draft.swipe?"1":"0");
        std::string order;
        for (auto index:draft.buttons) order+=char('0'+index);
        put("Buttons",order);
    }

    void build(CTabbedMenuWidget* tabs) {
        tabs->SetTabText(tab,WS("Nintendo Switch"));
        auto label=[&](UINT tag,int x,int y,int width,const WCHAR* text) {
            tabs->AddWidgetToTab(new CLabelWidget(tag,x,y,width,34,F_Small,text),tab);
        };
        auto button=[&](UINT tag,int x,int y,int width,const WCHAR* text) {
            tabs->AddWidgetToTab(new CButtonWidget(tag,x,y,width,36,text),tab);
        };
        label(0,30,65,420,NXW("ДВИЖЕНИЕ", "MOVEMENT"));
        label(0,535,65,400,NXW("КНОПКИ В ИГРЕ", "GAME BUTTONS"));
        const WCHAR* options[]={NXW("Режим ходьбы", "Movement mode"),NXW("До повтора", "Repeat delay"),NXW("Между шагами", "Step interval"),
            NXW("Чувствительность", "Sensitivity"),NXW("Диагонали", "Diagonals"),NXW("В новой комнате", "On room entry")};
        for (int i=0;i<6;++i) {
            label(0,30,109+46*i,219,options[i]);
            button(first+i,248,103+46*i,211,wszEmpty);
        }
        const WCHAR* names[]={NXW("Ждать", "Wait"),NXW("Отменить ход", "Undo move"),NXW("Начать комнату заново", "Restart room"),
            NXW("Повернуть меч влево", "Turn sword left"),NXW("Повернуть меч вправо", "Turn sword right"),NXW("Ещё один шаг", "Extra step"),NXW("Автоповтор", "Repeat")};
        for (int i=0;i<Movement::Count;++i) {
            label(0,535,109+46*i,281,names[i]);
            button(binding+i,820,103+46*i,119,wszEmpty);
        }
        button(reset,30,379,429,NXW("Вернуть стандартное управление", "Reset controls"));
        button(hints,30,425,429,wszEmpty);
        label(0,535,431,281,NXW("Шаг свайпом", "Swipe to step"));
        button(swipe,820,425,119,wszEmpty);
        label(0,30,477,219,NXW("Резервные копии", "Backups"));
        button(frequency,248,471,211,wszEmpty);
        label(0,535,477,281,NXW("Хранить копий", "Copies to keep"));
        button(copies,820,471,119,wszEmpty);
        label(hint,30,515,915,wszEmpty);
        label(0,30,555,915,NXW("Свайп — шаг. Касание бокового поля — поворот меча. Касание клетки — осмотр.", "Swipe to move. Tap a side panel to turn. Tap a tile to inspect it."));
    }

    void refresh(CWidget* screen) {
        auto caption=[&](UINT tag,const WSTRING& text) {
            static_cast<CButtonWidget*>(screen->GetWidget(tag))->SetCaption(text.c_str());
        };
        const WCHAR* modes[]={NXW("Один шаг", "Single step"),NXW("По кнопке", "Hold button"),NXW("Автоматически", "Automatic")};
        const WCHAR* sensitivity[]={NXW("Низкая", "Low"),NXW("Средняя", "Medium"),NXW("Высокая", "High")};
        const WCHAR* diagonals[]={NXW("Узкие", "Narrow"),NXW("Обычные", "Normal"),NXW("Широкие", "Wide")};
        const WCHAR* keys[]={WS("A"),WS("X"),WS("Y"),WS("L"),WS("R"),WS("ZL"),WS("ZR")};
        caption(hints,draft.hints?NXW("Скрыть боковые подсказки", "Hide side hints"):NXW("Показать боковые подсказки", "Show side hints"));
        caption(first,modes[draft.mode]);
        caption(swipe,draft.swipe?NXW("Вкл.", "On"):NXW("Выкл.", "Off"));
        const WCHAR* intervals[]={NXW("Ежедневно", "Daily"),NXW("Раз в 3 дня", "Every 3 days"),NXW("Раз в неделю", "Weekly"),
            NXW("Каждый запуск", "Every launch"),NXW("Выкл.", "Off")};
        caption(frequency,intervals[backup.frequency]);
        caption(copies,to_WSTRING(backup.keep));
        caption(first+1,to_WSTRING(draft.delay)+NXW(" мс", " ms"));
        caption(first+2,to_WSTRING(draft.interval)+NXW(" мс", " ms"));
        caption(first+3,sensitivity[draft.sensitivity]);
        caption(first+4,diagonals[draft.diagonals]);
        caption(first+5,draft.stopAtRoom?NXW("Остановиться", "Stop"):NXW("Продолжить", "Continue"));
        for (int i=0;i<Movement::Count;++i) {
            WSTRING key=keys[draft.buttons[i]];
            caption(binding+i,i==pending ? WS("[ ")+key+WS(" ]") : key);
        }
        static_cast<CLabelWidget*>(screen->GetWidget(hint))->SetText(pending<0 ?
            NXW("A меняет значение. Для обмена кнопок выберите два действия подряд.", "Press A to change a value. Select two actions to swap their buttons.") :
            NXW("Выберите второе действие для обмена или нажмите первое ещё раз.", "Select another action to swap, or select the first again to cancel."));
        screen->RequestPaint();
    }

    void begin(CWidget* screen) {
        draft=nxMotion;
        backup=nxReadBackupSettings();
        pending=-1;
        refresh(screen);
    }

    void click(CWidget* screen,UINT tag) {
        auto next=[](unsigned old,const std::initializer_list<unsigned> steps) {
            for (auto n:steps) if (n>old) return n;
            return *steps.begin();
        };
        if (tag>=binding && tag<reset) {
            int index=tag-binding;
            if (pending<0) pending=index;
            else {
                std::swap(draft.buttons[pending],draft.buttons[index]);
                pending=-1;
            }
        } else {
            pending=-1;
            switch (tag) {
                case frequency:
                    backup.frequency=BackupSettings::Frequency((backup.frequency+1)%BackupSettings::Count);
                    break;
                case copies: backup.keep=3-backup.keep; break;
                case hints: draft.hints=!draft.hints; break;
                case swipe: draft.swipe=!draft.swipe; break;
                case first: draft.mode=Movement::Mode((draft.mode+1)%3); break;
                case first+1: draft.delay=next(draft.delay,{150,250,350,450,600,800,1000}); break;
                case first+2: draft.interval=next(draft.interval,{80,100,125,150,200,250,350,500}); break;
                case first+3: draft.sensitivity=(draft.sensitivity+1)%3; break;
                case first+4: draft.diagonals=(draft.diagonals+1)%3; break;
                case first+5: draft.stopAtRoom=!draft.stopAtRoom; break;
                case reset: draft=ControllerConfig{}; break;
            }
        }
        refresh(screen);
    }
}
#undef NXW
