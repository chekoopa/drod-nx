#pragma once
#include <cstdint>

struct ControllerConfig {
    enum Mode { Single, Hybrid, Auto };
    Mode mode = Hybrid;
    uint32_t delay = 350, interval = 150;
    unsigned sensitivity = 1, diagonals = 1;
    bool stopAtRoom = true, hints = true, swipe = false;
    enum Action { Wait, Undo, Restart, Left, Right, Step, Repeat, Count };
    unsigned buttons[Count] = {0,1,2,3,4,5,6};

    bool bind(const char* order) {
        unsigned seen=0;
        for (unsigned i=0;i<Count;++i) {
            const unsigned index=order[i]-'0';
            if (index>=Count || (seen & (1u<<index))) return false;
            seen |= 1u<<index;
        }
        if (order[Count]) return false;
        for (unsigned i=0;i<Count;++i) buttons[i]=order[i]-'0';
        return true;
    }

    double threshold() const { return sensitivity==0 ? 22000 : sensitivity==2 ? 13000 : 17500; }
    double axisRatio() const {
        // Sine of the minimum angle off a cardinal axis to enter a diagonal.
        return diagonals==0 ? 0.5 : diagonals==2 ? 0.25881905 : 0.38268343;
    }
};

struct Movement : ControllerConfig {
    void stop() { armed = active = repeating = false; }

    // The direction is sampled by the caller only when a step is due.
    bool step(uint32_t now, bool menu, bool neutral, bool direction,
              bool zr, bool zlPressed, bool otherAction) {
        if (menu != inMenu || otherAction) {
            inMenu = menu;
            stop();
        }
        if (neutral) {
            armed = true;
            active = repeating = false;
            return false;
        }
        if (!direction) {
            repeating = false;
            return false;
        }
        const bool first = armed;
        if (first) {
            armed = false;
            active = !menu;
        }
        if (!active) return first;
        const bool manual = zlPressed && mode != Single;
        const bool repeat = mode == Auto || (mode == Hybrid && zr);
        if (!repeat) {
            repeating = false;
            return first || manual;
        }
        if (!repeating || manual) {
            repeating = true;
            last = now;
            wait = delay;
            return first || manual;
        }
        if (now - last < wait) return false;
        last = now; // Never queue catch-up moves after a slow frame.
        wait = interval;
        return true;
    }

private:
    bool inMenu = true, armed = false, active = false, repeating = false;
    uint32_t last = 0, wait = 0;
};
