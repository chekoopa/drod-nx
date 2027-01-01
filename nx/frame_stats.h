#pragma once
#include <cstdint>

// All times are monotonic milliseconds. A window starts at a completed
// presentation, so N elapsed intervals require N+1 timestamps.
struct NxFrameWindow {
    unsigned intervals=0, over50=0, over100=0;
    double elapsed=0, longest=0, renderTotal=0, renderMax=0;
    void add(double gap,double render) {
        ++intervals;
        elapsed+=gap;
        renderTotal+=render;
        if (gap>longest) longest=gap;
        if (render>renderMax) renderMax=render;
        if (gap>50) ++over50;
        if (gap>100) ++over100;
    }
    double fps() const {return elapsed>0 ? intervals*1000.0/elapsed : 0;}
};
