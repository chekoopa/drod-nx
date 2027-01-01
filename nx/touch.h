#pragma once
#include <cstdint>

// Horizon's touch panel reports 1280x720 even when the game is letterboxed.
// Commit on release so a held finger cannot repeat or click through a dialog.
struct NxTap {
    bool ready=false, tracking=false, moved=false, swiped=false;
    const void* owner=nullptr;
    unsigned finger=0;
    int startX=0, startY=0;
    int dx=0, dy=0;
    int side=0, rotation=0;
    uint32_t downAt=0;

    bool sample(const void* screen, unsigned count, unsigned id, int x, int y,
                int& outX, int& outY, bool panels=false, uint32_t now=0) {
        swiped=false;
        rotation=0;
        if (!count) {
            const bool hit=tracking && owner==screen && (!side || panels);
            tracking=false;
            ready=true;
            swiped=hit && dx*dx+dy*dy>=48*48;
            if (side) {
                if (hit && !moved && now-downAt<=350) rotation=side;
                return false; // A panel gesture never clicks a widget.
            }
            if (hit && !moved) {
                outX=(startX-160)*16/15;
                outY=startY*16/15;
            }
            return hit && !moved;
        }
        const int zone=x<160 ? -1 : x>=1120 ? 1 : 0;
        const bool inside=count==1 && x>=0 && x<1280 && y>=0 && y<720;
        if (ready && inside) {
            owner=screen;
            finger=id;
            startX=x;
            startY=y;
            side=zone;
            downAt=now;
            tracking=!side || panels;
            moved=false;
        }
        ready=false;
        if (!inside || screen!=owner || finger!=id || (side ? !panels : zone!=0))
            tracking=false;
        if (tracking) {
            dx=x-startX;
            dy=y-startY;
            if (zone!=side || dx*dx+dy*dy>16*16) moved=true;
        }
        return false;
    }

    // Same 22.5-degree boundary as the standard stick setting.
    int direction() const {
        if (!swiped) return -1;
        const int ax=dx<0?-dx:dx, ay=dy<0?-dy:dy;
        const int x=ax*1000>ay*414 ? (dx>0?1:-1) : 0;
        const int y=ay*1000>ax*414 ? (dy>0?1:-1) : 0;
        return (y+1)*3+x+1;
    }
};
