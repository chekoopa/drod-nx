#pragma once
#include <SDL_mixer.h>
#include <vector>

// Do not resume a voice or soundtrack already paused by a dialog.
struct SessionAudio {
    std::vector<int> channels;
    bool music=false,active=false;
    void pause() {
        if (active || !Mix_QuerySpec(nullptr,nullptr,nullptr)) return;
        active=true;
        music=Mix_PlayingMusic() && !Mix_PausedMusic();
        if (music) Mix_PauseMusic();
        const int count=Mix_AllocateChannels(-1);
        for (int i=0;i<count;++i) {
            if (!Mix_Playing(i) || Mix_Paused(i)) continue;
            channels.push_back(i);
            Mix_Pause(i);
        }
    }
    void resume() {
        if (!active) return;
        for (int i:channels) Mix_Resume(i);
        channels.clear();
        if (music) Mix_ResumeMusic();
        active=music=false;
    }
};
