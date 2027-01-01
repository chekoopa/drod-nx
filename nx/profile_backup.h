#pragma once
#include "save_journal.h"
#include "backup_settings.h"
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

namespace NxBackup {
constexpr const char* slots[]={"backups/0.nxb","backups/1.nxb"};
constexpr const char* temporary="backups/new.tmp";
constexpr const char* pending="backups/restore.pending";
constexpr const char* marker="backups/restore.tmp";
constexpr const char* ini="profile/drod.ini";
constexpr unsigned files=NxJournal::count+1;
inline const char* path(unsigned i) { return i==files-1 ? ini : NxJournal::paths[i]; }

struct Header {
    uint32_t magic=0x3142584e; // NXB1
    uint32_t mode=0, generation=0, day=0, size[files]={}, checksum=0;
};
static_assert(sizeof(Header)==(files+5)*4);
inline uint32_t crc(const void* data,size_t n,uint32_t prev=0) {
    return crc32(prev,static_cast<const Bytef*>(data),n);
}
inline bool directory(const char* name) {
    struct stat s{};
    if (!stat(name,&s)) return S_ISDIR(s.st_mode);
    if (errno!=ENOENT) return false;
#ifdef _WIN32
    return !_mkdir(name);
#else
    return !mkdir(name,0777);
#endif
}
inline bool absent(const char* file) {
    struct stat s{};
    return stat(file,&s)!=0 && errno==ENOENT;
}
// Only inspect the fixed header on ordinary launches. Verify the entire
// payload before offering a restore or discarding the other generation.
inline Header inspect(const char* name,bool expanded) {
    Header h;
    struct stat s{};
    if (stat(name,&s) || !S_ISREG(s.st_mode)) return {};
    FILE* f=fopen(name,"rb");
    if (!f) return {};
    bool ok=fread(&h,sizeof h,1,f)==1;
    fclose(f);
    if (!ok || h.magic!=Header{}.magic || h.mode!=unsigned(expanded) ||
        !h.generation || !h.day || h.checksum!=crc(&h,sizeof h-4)) return {};
    uint64_t bytes=sizeof h+4;
    for (unsigned i=0;i<files;++i) {
        if (i<NxJournal::count && !h.size[i]) return {};
        bytes+=h.size[i];
    }
    return bytes==uint64_t(s.st_size) ? h : Header{};
}
using Databases=c4_Storage* const[NxJournal::count];
inline bool transfer(FILE* in,FILE* out,uint32_t n,uint32_t& sum,c4_Storage* db=nullptr) {
    auto& block=NxJournal::block;
    uint32_t pos=0;
    while (n) {
        const unsigned k=n>sizeof block ? sizeof block : n;
        const bool ok=db ? db->Strategy().DataRead(pos,block,k)==int(k) : in && fread(block,1,k,in)==k;
        if (!ok || (out && fwrite(block,1,k,out)!=k)) return false;
        sum=crc(block,k,sum);
        pos+=k;
        n-=k;
    }
    return true;
}
inline bool snapshot(const Header& h,Databases& db) {
    FILE* out=fopen(temporary,"wb");
    if (!out) return false;
    bool ok=fwrite(&h,sizeof h,1,out)==1;
    uint32_t sum=crc(&h,sizeof h);
    for (unsigned i=0;ok && i<files;++i) if (h.size[i]) {
        if (i<NxJournal::count) {
            ok=transfer(nullptr,out,h.size[i],sum,db[i]);
        } else {
            FILE* in=fopen(ini,"rb");
            ok=transfer(in,out,h.size[i],sum) && fgetc(in)==EOF && !ferror(in);
            if (in) fclose(in);
        }
    }
    return NxJournal::finish(out,ok && fwrite(&sum,sizeof sum,1,out)==1);
}
inline bool read(const char* name,const Header& h,bool apply=false) {
    if (!h.generation) return false;
    FILE* in=fopen(name,"rb");
    if (!in) return false;
    Header actual;
    bool ok=fread(&actual,sizeof actual,1,in)==1 && !memcmp(&actual,&h,sizeof h);
    uint32_t sum=crc(&h,sizeof h),stored=0;
    for (unsigned i=0;ok && i<files;++i) {
        if (!h.size[i]) {
            if (apply && i==files-1 && !absent(ini)) ok=remove(ini)==0;
            continue;
        }
        FILE* out=apply ? fopen(path(i),"wb") : nullptr;
        ok=(!apply || out) && transfer(in,out,h.size[i],sum);
        if (out) ok=NxJournal::finish(out,ok);
    }
    ok=ok && fread(&stored,sizeof stored,1,in)==1 && stored==sum && fgetc(in)==EOF && !ferror(in);
    return !fclose(in) && ok;
}
enum class Result { Skipped, Created, Failed };
inline Result scheduled(bool expanded,uint32_t day,Databases& db,BackupSettings settings={}) {
    if (settings.frequency==BackupSettings::Off) return Result::Skipped;
    if (!day || !absent(pending) || !absent(NxJournal::pending)) return Result::Failed;
    Header h;
    h.mode=expanded;
    h.day=day;
    Header a[2]={inspect(slots[0],expanded),inspect(slots[1],expanded)};
    const unsigned newest=a[1].generation>a[0].generation;
    if (!settings.due(a[newest].day,day)) return Result::Skipped;
    h.generation=a[newest].generation+1;
    if (!h.generation) return Result::Failed;
    for (unsigned i=0;i<files;++i) {
        if (i<NxJournal::count) {
            if (!db[i] || db[i]->Strategy()._baseOffset) return Result::Failed;
            const auto size=db[i]->Strategy().FileSize();
            if (size<=0) return Result::Failed;
            h.size[i]=size;
            continue;
        }
        struct stat s{};
        if (stat(path(i),&s)) {
            if (i==files-1 && errno==ENOENT) continue;
            return Result::Failed;
        }
        if (!S_ISREG(s.st_mode) || s.st_size<=0 || uint64_t(s.st_size)>UINT32_MAX)
            return Result::Failed;
        h.size[i]=s.st_size;
    }
    h.checksum=crc(&h,sizeof h-4);
    if (!directory("backups") || !snapshot(h,db) || !read(temporary,h)) {
        NxJournal::discard(temporary);
        return Result::Failed;
    }
    // Keep the newest intact generation. A torn new copy never replaces it.
    unsigned target=newest^1;
    if (!a[newest].generation || (a[target].generation && !read(slots[newest],a[newest])))
        target=newest;
    const auto dest=slots[target];
    if ((!absent(dest) && remove(dest)) || rename(temporary,dest)) {
        NxJournal::discard(temporary);
        return Result::Failed;
    }
    // Retire the previous generation only after publishing the verified one.
    if (settings.keep==1 && a[target^1].generation && remove(slots[target^1]))
        fprintf(stderr,"Backup created but could not retire previous copy\n");
    return Result::Created;
}
// A confirmed restore is retryable. Never rotate or open Metakit until
// this exact generation has been fully applied and flushed.
inline bool resume(bool expanded) {
    NxJournal::discard(temporary);
    NxJournal::discard(marker);
    if (absent(pending)) return true;
    FILE* in=fopen(pending,"rb");
    if (!in) return false;
    Header requested;
    bool ok=fread(&requested,sizeof requested,1,in)==1 && fgetc(in)==EOF && !ferror(in);
    fclose(in);
    if (!ok || !absent(NxJournal::pending)) return false;
    for (auto slot:slots) {
        auto h=inspect(slot,expanded);
        if (h.generation && !memcmp(&requested,&h,sizeof h))
            return read(slot,h) && directory("profile") && read(slot,h,true) && !remove(pending);
    }
    return false;
}
inline bool restore(bool expanded,unsigned index,const Header& h) {
    if (index>1 || !absent(pending) || !absent(NxJournal::pending)) return false;
    auto current=inspect(slots[index],expanded);
    if (memcmp(&current,&h,sizeof h) || !read(slots[index],h)) return false;
    FILE* out=fopen(marker,"wb");
    if (!out) return false;
    return NxJournal::publish(out,fwrite(&h,sizeof h,1,out)==1,marker,pending) &&
        resume(expanded);
}
}
