#pragma once
#include <cstdint>

// Require a neutral sample after a focus or controller change. A held
// button can otherwise look like a fresh press on the first HID report.
struct InputGate {
    uint32_t style=0, attributes=0;
    bool waiting=true;
    uint32_t changedAt=0;
    bool settling=false;

    void reset(uint32_t now) {
        waiting=true;
        changedAt=now;
        settling=true;
    }

    bool changed(uint32_t nextStyle, uint32_t nextAttributes, uint32_t now) {
        if (style==nextStyle && attributes==nextAttributes) return false;
        style=nextStyle;
        attributes=nextAttributes;
        reset(now);
        return true;
    }

    bool accept(bool connected, uint64_t held, double left, double right, uint32_t now) {
        // The first report can be empty before held controls arrive.
        // Count from the last interruption, not from button release.
        if (settling && now-changedAt<50) return false;
        settling=false;
        if (!connected) reset(now);
        else if (!held && left<9000 && right<9000) waiting=false;
        return !waiting;
    }
};
