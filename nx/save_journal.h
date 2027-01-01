#pragma once
#include <mk4.h>
#include <zlib.h>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace NxJournal {
constexpr const char* pending="profile/commit.undo";
constexpr const char* temp="profile/commit.tmp";
constexpr const char* paths[]={"profile/data.dat","profile/hold.dat","profile/player.dat",
                               "profile/save.dat","profile/text.dat"};
constexpr unsigned count=sizeof(paths)/sizeof(paths[0]);
struct Header {
    uint32_t magic=0x314a584e; // NXJ1
    uint32_t size[count]={};
};
static unsigned char block[32768];

// Only unpublished files may be discarded. Keep the original I/O error.
inline void discard(const char* path) {
    const int code=errno;
#ifdef _WIN32
    _unlink(path);
#else
    unlink(path);
#endif
    errno=code;
}
inline bool finish(FILE* out,bool ok) {
    if (ok) ok=fflush(out)==0;
#ifdef _WIN32
    if (ok) ok=_commit(_fileno(out))==0;
#else
    if (ok) ok=fsync(fileno(out))==0;
#endif
    const int code=errno;
    const bool closed=fclose(out)==0;
    if (!ok) errno=code;
    return ok && closed;
}

inline bool publish(FILE* out,bool ok,const char* staging,const char* destination) {
    if (finish(out,ok) && !rename(staging,destination)) return true;
    discard(staging);
    return false;
}

// Read through Metakit's open handles. Its uncommitted changes are in memory.
inline bool begin(c4_Storage* const (&db)[count]) {
    Header header;
    for (unsigned i=0;i<count;++i) if (db[i]) {
        auto& source=db[i]->Strategy();
        const auto size=source.FileSize();
        if (size<=0 || source._baseOffset!=0) return false;
        header.size[i]=size;
    }
    FILE* out=fopen(temp,"wb");
    if (!out) return false;
    bool ok=fwrite(&header,sizeof header,1,out)==1;
    uint32_t crc=crc32(0,reinterpret_cast<const Bytef*>(&header),sizeof header);
    for (unsigned i=0;i<count;++i) {
        for (uint32_t pos=0;ok && pos<header.size[i];) {
            const int n=header.size[i]-pos>sizeof block ? sizeof block : header.size[i]-pos;
            ok=db[i]->Strategy().DataRead(pos,block,n)==n && fwrite(block,n,1,out)==1;
            if (ok) crc=crc32(crc,block,n);
            pos+=n;
        }
    }
    ok=ok && fwrite(&crc,sizeof crc,1,out)==1;
    return publish(out,ok,temp,pending);
}

// Verify the entire set before truncating any target. Keep the journal until
// every file is durable, so another interruption during recovery is retryable.
inline bool replay(FILE* in,bool restore) {
    Header header;
    if (fread(&header,sizeof header,1,in)!=1 || header.magic!=Header{}.magic) return false;
    uint32_t crc=crc32(0,reinterpret_cast<const Bytef*>(&header),sizeof header);
    for (unsigned i=0;i<count;++i) if (header.size[i]) {
        FILE* out=restore ? fopen(paths[i],"wb") : nullptr;
        if (restore && !out) return false;
        bool ok=true;
        for (uint32_t left=header.size[i];ok && left;) {
            const unsigned n=left>sizeof block ? sizeof block : left;
            ok=fread(block,n,1,in)==1 && (!out || fwrite(block,n,1,out)==1);
            if (ok) crc=crc32(crc,block,n);
            left-=n;
        }
        if (out) ok=finish(out,ok);
        if (!ok) return false;
    }
    uint32_t expected;
    return fread(&expected,sizeof expected,1,in)==1 && expected==crc &&
           fgetc(in)==EOF && !ferror(in);
}

inline bool recover() {
    discard(temp);
    FILE* in=fopen(pending,"rb");
    if (!in) return errno==ENOENT;
    const bool ok=replay(in,false) && fseek(in,0,SEEK_SET)==0 && replay(in,true);
    if (fclose(in)!=0 || !ok || remove(pending)!=0) return false;
    fprintf(stderr,"Restored profile after interrupted commit\n");
    return true;
}
}
