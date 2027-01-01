#pragma once
#include <sys/stat.h>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <zlib.h>

extern bool nxEnglish;
inline const char* nxMsg(const char* ru,const char* en) {
    return nxEnglish ? en : ru;
}

struct NxIssue {
    const char* message;
    const char* file;
    const char* advice;
    int code;
};

// First installation does not yet have player.dat or save.dat. Run after
// journal recovery so interrupted writes can be repaired before validation.
inline NxIssue nxCheckInstall(bool expanded,bool dataOnly=false) {
    const auto data=nxMsg("Скопируйте папку Data из архива этой версии игры. Сохраните свою папку profile.",
        "Copy the Data folder for this edition from the installation ZIP. Keep your profile folder.");
    const auto profile=nxMsg("Сначала скопируйте всю папку profile на ПК. Восстановите её из своей резервной копии. Для первой установки распакуйте архив полностью.",
        "Back up the entire profile folder on your PC first. Restore it from a backup. For a new installation, extract the complete ZIP.");
    struct stat s{};
    const char* flag="Data/classic.flag";
    const bool present=stat(flag,&s)==0;
    if (present==expanded || (present && !S_ISREG(s.st_mode)) || (!present && errno!=ENOENT))
        return {nxMsg("Проверьте папку Data для выбранной версии игры.",
            "Check the Data folder for this edition."),flag,
                expanded ? nxMsg("В Expanded обнаружен маркер Classic. Проверьте содержимое папки Data и не смешивайте две версии.",
                    "Expanded found a Classic marker. Keep Classic and Expanded in separate folders.") : data,0};
    struct File { const char* name; bool db=false,optional=false; long size=0; };
    const File required[]={
        {"Data/drod5_0.dat",false,false,expanded ? 424134620 : 431723},
        {"Data/Fonts/times.ttf"},
        {"profile/data.dat",true},{"profile/hold.dat",true},{"profile/text.dat",true},
        {"profile/player.dat",true,true},{"profile/save.dat",true,true}
    };
    for (const auto& [path,db,optional,size]:required) {
        if (db && dataOnly) continue;
        if (stat(path,&s)!=0) {
            if (optional && errno==ENOENT) continue;
            return {nxMsg("Не удалось открыть файл игры.", "Could not open a game file."),path,db ? profile : data,errno};
        }
        if (!S_ISREG(s.st_mode) || s.st_size<=0)
            return {nxMsg("Вместо файла найдена папка или пустой файл.",
                "Expected a file but found a folder or an empty file."),path,db ? profile : data,0};
        if (size && s.st_size!=size)
            return {nxMsg("Размер базы игры не совпадает с этой сборкой.",
                "The database size does not match this edition."),path,data,0};
    }
    return {};
}

// Run after journal/backup recovery and before Metakit opens any databases.
// An existing profile is never merged with the clean installation.
inline NxIssue nxPrepareInstall(bool expanded,bool hasBackup) {
    struct stat s{};
    if (!stat("profile",&s)) return nxCheckInstall(expanded);
    if (errno!=ENOENT || hasBackup)
        return {nxMsg("Профиль недоступен.", "Cannot access the profile."),"profile",nxMsg("Проверьте карту и восстановите профиль из резервной копии.",
            "Check the card and restore your profile from a backup."),errno};
    const auto issue=nxCheckInstall(expanded,true);
    if (issue.message) return issue;
    constexpr const char* seed="Data/Initial";
    constexpr const char* index="Data/Initial.crc";
    auto invalid=[](const char* path,int code=0) -> NxIssue {
        return {nxMsg("Повреждены или отсутствуют начальные данные.",
            "The initial game data is missing or damaged."),path,
            nxMsg("Если вы уже играли, восстановите папку profile из копии. Для первой установки распакуйте полный архив заново.",
                "If you have played before, restore your profile folder from a backup. For a new installation, extract the complete ZIP again."),code};
    };
    struct Manifest {
        char magic[4];
        uint32_t mode;
        struct { uint32_t size,crc; } files[3];
    } m{};
    static_assert(sizeof m==32);
    FILE* in=fopen(index,"rb");
    if (!in) return invalid(index,errno);
    const bool valid=fread(&m,sizeof m,1,in)==1 && fgetc(in)==EOF && !ferror(in);
    fclose(in);
    if (!valid || memcmp(m.magic,"NXI1",4) || m.mode!=unsigned(expanded)) return invalid(index);
    // Never promote extra files (in particular player.dat or save.dat).
    DIR* dir=opendir(seed);
    if (!dir) return invalid(seed,errno);
    unsigned count=0;
    while (auto* e=readdir(dir))
        if (strcmp(e->d_name,".") && strcmp(e->d_name,"..")) ++count;
    closedir(dir);
    if (count!=3) return invalid(seed);
    const char* paths[]={"Data/Initial/data.dat","Data/Initial/hold.dat","Data/Initial/text.dat"};
    for (unsigned i=0;i<3;++i) {
        const auto path=paths[i];
        if (stat(path,&s) || !S_ISREG(s.st_mode) || !m.files[i].size || uint64_t(s.st_size)!=m.files[i].size)
            return invalid(path);
        in=fopen(path,"rb");
        if (!in) return invalid(path,errno);
        unsigned char buffer[4096];
        uint32_t crc=0,total=0;
        while (const size_t n=fread(buffer,1,sizeof buffer,in)) {
            crc=crc32(crc,buffer,n);
            total+=n;
        }
        const bool ok=!ferror(in) && total==m.files[i].size && crc==m.files[i].crc;
        fclose(in);
        if (!ok) return invalid(path);
    }
    // One directory rename on the same volume, no partial profile on copy failure.
    if (!stat("profile",&s) || errno!=ENOENT || rename(seed,"profile"))
        return {nxMsg("Не удалось создать профиль.", "Could not create the profile."),"profile",nxMsg("Проверьте доступ к карте и свободное место. Сохраните имеющийся профиль.",
            "Check that the card is writable and has free space. Keep any existing profile."),errno};
    return nxCheckInstall(expanded);
}
