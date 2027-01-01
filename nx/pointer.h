#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

struct NxPointer {
    double x=512,y=384;
    uint32_t last=0;
    bool visible=false;

    int anchorX=0,anchorY=0,drag=0;
    void hide() { visible=false; drag=0; }
    void begin(int button) {
        anchorX=int(x);
        anchorY=int(y);
        drag=button;
    }
    bool move(uint32_t now,int dx,int dy,bool click) {
        const auto elapsed=visible ? std::min<uint32_t>(now-last,40) : 16u;
        last=now;
        const double radius=std::hypot(dx,dy);
        if (radius<=9000 && !click) return false;
        const int oldX=int(x),oldY=int(y);
        if (radius>9000) {
            const double strength=std::min(1.0,(radius-9000)/23768);
            const double scale=elapsed*(0.045+0.83*strength*strength)/radius;
            x=std::clamp(x+dx*scale,0.0,1023.0);
            y=std::clamp(y-dy*scale,0.0,767.0);
        }
        bool changed=!visible || oldX!=int(x) || oldY!=int(y);
        visible=true;
        return changed;
    }
};
