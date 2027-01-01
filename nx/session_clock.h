#pragma once
#include <cstdint>

// Horizon may deliver both focus changes in one pump after suspension.
// In that case the last foreground sample is our last known active instant.
struct SessionClock {
    uint32_t last=0, elapsed=0;
    bool paused=false;
    uint32_t sample(uint32_t now,bool background=false) {
        if (!paused && !background) elapsed+=now-last;
        last=now;
        paused=background;
        return elapsed;
    }
};
