#pragma once
#include <cstdlib>
#include <cstdint>

// Score the gap between the facing edges. Prefer overlapping rows or columns
// so a wide control can still reach a narrow button below it.
struct FocusRect {
    int x,y,w,h;
    int64_t score(FocusRect b, int dx, int dy) const {
        const int ax = 2*(b.x-x)+b.w-w, ay = 2*(b.y-y)+b.h-h;
        const int forward = ax*dx+ay*dy;
        if (forward <= 0) return INT64_MAX;
        const int across = std::abs(dx ? ay : ax);
        const int crossGap = across - (dx ? h+b.h : w+b.w);
        const int gap = forward - (dx ? w+b.w : h+b.h);
        if (gap < 0 && crossGap >= 0) return INT64_MAX;
        return int64_t(gap>0 ? gap : 0)*8 + int64_t(crossGap>0 ? crossGap : 0)*24
             + forward + across;
    }
};
