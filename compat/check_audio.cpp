// Read-only audio inventory and decoder smoke test for local KDD and TSS databases.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_mixer.h>
#include <mk4.h>
#include <cstdio>
#include <cstring>
#include <filesystem>

int main(int argc,char** argv) {
    SDL_SetMainReady();
    SDL_setenv("SDL_AUDIODRIVER","dummy",1);
    if (argc<2 || SDL_Init(SDL_INIT_AUDIO) || Mix_OpenAudio(48000,AUDIO_S16SYS,2,1024))
        return 1;
    for (int i=1;i<argc;++i) {
        if (std::filesystem::is_directory(argv[i])) {
            unsigned decoded=0;
            for (const auto& file:std::filesystem::directory_iterator(argv[i])) {
                if (!file.is_regular_file() || SDL_strcasecmp(file.path().extension().string().c_str(),".ogg")) continue;
                const auto path=file.path().u8string();
                Mix_Chunk* sample=Mix_LoadWAV(path.c_str());
                if (!sample || !sample->alen) {
                    fprintf(stderr,"Cannot decode %s: %s\n",path.c_str(),Mix_GetError());
                    return 5;
                }
                Mix_FreeChunk(sample);
                ++decoded;
            }
            if (!decoded) return 6;
            printf("Sounds %d: %u files decoded\n",i,decoded);
            continue;
        }
        c4_Storage db(argv[i],0);
        c4_View data=db.View("Data");
        unsigned empty=0,streams=0,effects=0;
        for (int j=0;j<data.GetSize();++j) {
            const int type=c4_IntProp("DataFormat")(data[j]);
            if (type!=40 && type!=41) continue;
            c4_Bytes b=c4_BytesProp("RawData")(data[j]);
            if (!b.Size()) { ++empty; continue; }
            auto source=[&](){return SDL_RWFromConstMem(b.Contents(),b.Size());};
            Mix_Music* music=Mix_LoadMUS_RW(source(),1);
            if (!music || Mix_GetMusicType(music)!=MUS_OGG) {
                fprintf(stderr,"Unexpected stream at row %d: %s\n",j,Mix_GetError());
                return 2;
            }
            ++streams;
            Mix_FreeMusic(music);
            if (b.Size()<65536 && effects<20) {
                Mix_Chunk* sample=Mix_LoadWAV_RW(source(),1);
                if (!sample || !sample->alen) return 3;
                ++effects;
                Mix_FreeChunk(sample);
            }
        }
        if (!streams || !effects) return 4;
        printf("DB %d: %u Vorbis streams opened, %u empty records, %u samples decoded\n",
               i,streams,empty,effects);
    }
    Mix_CloseAudio();
    SDL_Quit();
}
