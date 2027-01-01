#include <switch.h>

#include <cstdio>
#include <unistd.h>
#include "save_journal.h"
#include "profile_backup.h"
#include <ctime>

#include "startup.h"
#include "kdd_language.h"
bool nxEnglish=false;
#ifdef DROD_EXPANDED
#define NX_ROOT "sdmc:/switch/drod-expanded"
constexpr bool expanded=true;
const char16_t* nxAppPath() {return u"sdmc:/switch/drod-expanded/drod-expanded.nro";}
#else
#define NX_ROOT "sdmc:/switch/drod"
constexpr bool expanded=false;
const char16_t* nxAppPath() {return u"sdmc:/switch/drod/drod.nro";}
#endif


static bool logOpen=false;
static void showIssue(NxIssue issue) {
    char message[512], details[1800];
    snprintf(message,sizeof message,"DROD %s\n%s\n%s",expanded ? "Expanded" : "Classic",
             issue.message,issue.file);
    snprintf(details,sizeof details,nxMsg("%s\n\nПапка игры\n" NX_ROOT "\n%s\nКод %d",
                                         "%s\n\nGame folder\n" NX_ROOT "\n%s\nCode %d"),
             issue.advice,logOpen ? nxMsg("Журнал startup.log", "Log: startup.log") : nxMsg("Записать журнал не удалось.", "Could not write the log."),issue.code);
    if (logOpen) {
        fprintf(stderr,"%s\n%s\n",message,details);
        fflush(stderr);
    }
    // Horizon renders UTF-8 even when SDL or the game's font failed to load.
    ErrorApplicationConfig config{};
    Result result=errorApplicationCreate(&config,message,details);
    if (R_SUCCEEDED(result)) result=errorApplicationShow(&config);
    if (R_FAILED(result) && logOpen) fprintf(stderr,"Error applet failed %x\n",unsigned(result));
}

void nxInitError(const char* stage,int code) {
    showIssue({nxMsg("Игра не запустилась.", "The game could not start."),stage ? stage : nxMsg("Запуск","Startup"),
        nxMsg("Проверьте файлы игры и свободное место на карте. Запустите hbmenu с удержанием R при запуске игры. Если ошибка повторится, сохраните журнал.",
            "Check the game files and free space on the card. Hold R while launching a game to open hbmenu in application mode. If the problem persists, keep the log."),code});
}

// Do not run database destructors after an I/O failure: another commit
// could overwrite the only rollback copy.
[[noreturn]] static void profileError(const char* operation) {
    const int code=errno;
    if (logOpen) fprintf(stderr,"Profile error: %s (errno %d). Keep profile/commit.undo and check SD space.\n",
            operation,code);
    showIssue({code==ENOSPC ? nxMsg("Недостаточно места на SD-карте.", "Not enough space on the microSD card.") :
        nxMsg("Ошибка сохранения или восстановления профиля.",
            "Could not save or recover the profile."),operation,
        nxMsg("Скопируйте папку profile на ПК. Сохраните commit.undo. Проверьте свободное место и состояние карты, затем запустите игру снова.",
            "Copy the profile folder to your PC. Keep commit.undo. Check the card and free space before starting the game again."),code});
    _exit(1);
}

void nxCommit(c4_Storage* const (&db)[5]) {
    if (!NxJournal::begin(db)) profileError(nxMsg("Подготовка отката", "Preparing rollback"));
    for (unsigned i=0;i<NxJournal::count;++i)
        if (db[i] && !db[i]->Commit()) profileError(NxJournal::paths[i]);
    if (remove(NxJournal::pending)!=0) profileError(nxMsg("Завершение записи", "Finishing commit"));
}
static bool restored=false;
void nxScheduledBackup() {
    if (restored) return;
    extern BackupSettings nxReadBackupSettings();
    const auto settings=nxReadBackupSettings();
    if (settings.frequency==BackupSettings::Off) {
        if (logOpen) fprintf(stderr,"Backup disabled\n");
        return;
    }
    const time_t now=time(nullptr);
    const auto t=localtime(&now);
    if (!t || t->tm_year<120) return;
    const unsigned day=(t->tm_year+1900)*10000+(t->tm_mon+1)*100+t->tm_mday;
    extern c4_Storage *m_pDataStorage,*m_pHoldStorage,*m_pPlayerStorage,*m_pSaveStorage,*m_pTextStorage;
    c4_Storage* db[]={m_pDataStorage,m_pHoldStorage,m_pPlayerStorage,m_pSaveStorage,m_pTextStorage};
    const auto result=NxBackup::scheduled(expanded,day,db,settings);
    const int code=errno;
    if (logOpen) fprintf(stderr,"Backup %u %s\n",day,
        result==NxBackup::Result::Created ? "created" :
        result==NxBackup::Result::Skipped ? "not due" : "failed, check SD space");
    if (result==NxBackup::Result::Failed)
        showIssue({nxMsg("Резервная копия не создана.", "Could not create a backup."),"backups",
            nxMsg("Игра продолжит запуск. Проверьте свободное место и состояние SD-карты. При следующем запуске игра повторит попытку.",
                "The game will continue to start. Check the card and free space. The game will retry at the next launch."),code});
}

[[noreturn]] static void restoreError() {
    showIssue({nxMsg("Не удалось восстановить профиль.", "Could not restore the profile."),"backups/restore.pending",
        nxMsg("Сохраните папки backups и profile на ПК. Проверьте карту и свободное место. Не удаляйте файлы до повторного запуска.",
            "Copy backups and profile to your PC. Check the card and free space. Keep all files until you have tried starting the game again."),errno});
    _exit(1);
}
static void restoreMenu() {
    NxBackup::Header h[2];
    unsigned order[2]={0,1},n=0;
    for (unsigned i=0;i<2;++i) {
        h[i]=NxBackup::inspect(NxBackup::slots[i],expanded);
        if (NxBackup::read(NxBackup::slots[i],h[i])) order[n++]=i;
    }
    if (!n) {
        showIssue({nxMsg("Нет исправных резервных копий.", "No valid backups found."),"backups",
            nxMsg("Профиль не изменён. Проверьте копии на ПК.",
                "Your profile has not changed. Check your backups on a PC."),0});
        return;
    }
    if (n==2 && h[1].generation>h[0].generation) { order[0]=1; order[1]=0; }
    char choices[80]={};
    for (unsigned i=0;i<n;++i) {
        const unsigned d=h[order[i]].day;
        const size_t pos=strlen(choices);
        snprintf(choices+pos,sizeof choices-pos,"%s%u   %02u.%02u.%04u",i?"     ":"",i+1,d%100,d/100%100,d/10000);
    }
    SwkbdConfig keyboard{};
    Result result=swkbdCreate(&keyboard,0);
    char answer[16]={};
    if (R_SUCCEEDED(result)) {
        swkbdConfigMakePresetDefault(&keyboard);
        swkbdConfigSetType(&keyboard,SwkbdType_NumPad);
        swkbdConfigSetHeaderText(&keyboard,expanded ? nxMsg("Заменить профиль Expanded?", "Replace Expanded profile?") : nxMsg("Заменить профиль Classic?", "Replace Classic profile?"));
        swkbdConfigSetSubText(&keyboard,choices);
        swkbdConfigSetGuideText(&keyboard,nxMsg("Введите номер копии. Текущий прогресс будет заменён.",
            "Enter a backup number. This replaces current progress."));
        swkbdConfigSetOkButtonText(&keyboard,nxMsg("Заменить", "Replace"));
        swkbdConfigSetStringLenMin(&keyboard,1);
        swkbdConfigSetStringLenMax(&keyboard,1);
        result=swkbdShow(&keyboard,answer,sizeof answer);
        swkbdClose(&keyboard);
    }
    if (R_FAILED(result) || answer[0]<'1' || answer[0]>'0'+int(n) || answer[1]) return;
    const unsigned index=order[answer[0]-'1'];
    if (!NxBackup::restore(expanded,index,h[index])) restoreError();
    restored=true;
    if (logOpen) fprintf(stderr,"Restored backup %u\n",h[index].day);
}
// Recovery may be needed before it is safe to open profile/text.dat.
static bool startupEnglish() {
    if (R_FAILED(setInitialize())) return false;
    u64 code=0;
    SetLanguage language=SetLanguage_RU;
    const bool ok=R_SUCCEEDED(setGetSystemLanguage(&code)) &&
                  R_SUCCEEDED(setMakeLanguage(code,&language));
    setExit();
    return ok && language!=SetLanguage_RU;
}

void nxStart() {
    nxEnglish=startupEnglish();
    if (chdir(NX_ROOT)!=0) {
        showIssue({nxMsg("Папка игры недоступна.", "Cannot access the game folder."),NX_ROOT,nxMsg("Распакуйте папку switch из полного архива в корень карты памяти.",
            "Extract the switch folder from your installation ZIP to the root of the microSD card."),errno});
        _exit(1);
    }
    if (freopen(NX_ROOT "/startup.log","w",stderr)) {
        logOpen=true;
        setvbuf(stderr, nullptr, _IONBF, 0);
        fprintf(stderr,"DROD-NX 0.9.39 " NX_ROOT ", applet type %d, startup language %s\n",
                int(appletGetAppletType()),nxEnglish ? "English" : "Russian");
    }
    if (!NxJournal::recover()) profileError("profile/commit.undo");
    restored=!NxBackup::absent(NxBackup::pending);
    if (!NxBackup::resume(expanded)) restoreError();
    if (!restored) {
        padConfigureInput(1,HidNpadStyleSet_NpadStandard);
        PadState pad{};
        padInitializeDefault(&pad);
        for (int i=0;i<12;++i) {
            svcSleepThread(10000000);
            padUpdate(&pad);
            if (padGetButtons(&pad)&HidNpadButton_Minus) { restoreMenu(); break; }
        }
    }
    const bool hasBackup=!NxBackup::absent(NxBackup::slots[0]) || !NxBackup::absent(NxBackup::slots[1]);
    const auto issue=nxPrepareInstall(expanded,hasBackup);
    if (issue.message) {
        if (issue.file && (!strcmp(issue.file,"profile") || !strncmp(issue.file,"profile/",8)) && !restored && hasBackup) {
            showIssue({issue.message,issue.file,
                nxMsg("Сохраните папки profile и backups на ПК. Удерживайте минус при запуске для восстановления.",
                    "Copy profile and backups to your PC. Hold Minus during startup to restore a backup."),issue.code});
            _exit(1);
        }
        showIssue(issue);
        _exit(1);
    }
    nxEnglish=nxEnglishProfile("profile/text.dat");
    if (logOpen) fprintf(stderr,"KDD language: %s\n",nxEnglish ? "English" : "Russian");
    if (!NxBackup::directory("profile/Homemade") && logOpen)
        fprintf(stderr,"Cannot create profile/Homemade for exports (errno %d)\n",errno);
    if ((NxBackup::absent("profile/player.dat") || NxBackup::absent("profile/save.dat")) &&
        hasBackup) {
        showIssue({nxMsg("Файлы прогресса отсутствуют.", "Progress files are missing."),"profile",
            nxMsg("Удерживайте минус при запуске для восстановления. Для новой игры сначала перенесите папку backups на ПК.",
                "Hold Minus during startup to restore a backup. To start over, move the backups folder to your PC first."),0});
        _exit(1);
    }
}

#include <string>
bool nxKeyboard(std::string& value, unsigned limit, bool digits, bool password) {
    SwkbdConfig config{};
    Result result=swkbdCreate(&config,0);
    if (R_FAILED(result)) {
        fprintf(stderr,"keyboard create failed %x\n",unsigned(result));
        return false;
    }
    swkbdConfigMakePresetDefault(&config);
    if (digits) swkbdConfigSetType(&config,SwkbdType_NumPad);
    if (password) swkbdConfigSetPasswordFlag(&config,1);
    else swkbdConfigSetInitialText(&config,value.c_str());
    swkbdConfigSetReturnButtonFlag(&config,0);
    swkbdConfigSetStringLenMax(&config,limit>500 ? 500 : limit);
    char out[2049]={};
    result=swkbdShow(&config,out,sizeof(out));
    swkbdClose(&config);
    extern void nxInterruptInput();
    nxInterruptInput();
    if (R_FAILED(result)) return false;
    value=out;
    return true;
}
