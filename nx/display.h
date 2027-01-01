#pragma once
#include <SDL.h>
#include <algorithm>

namespace NxDisplay {
constexpr Uint32 flags=SDL_WINDOW_BORDERLESS | SDL_WINDOW_RESIZABLE;
inline SDL_Point initial(bool docked) {
    return docked ? SDL_Point{1920,1080} : SDL_Point{1280,720};
}

// Keep the game texture at its native resolution, including across resizes.
inline void layout(int w,int h,SDL_Rect& view,double& scale) {
    if (w<=0 || h<=0) return;
    scale=std::min(w/1024.0,h/768.0);
    view.w=int(1024*scale+0.5);
    view.h=int(768*scale+0.5);
    view.x=(w-view.w)/2;
    view.y=(h-view.h)/2;
}

// A queued SDL window event can still describe the previous output.
struct Output {
    int width=0,height=0;
    bool sync(SDL_Renderer* renderer,SDL_Rect& view,double& scale) {
        int w,h;
        if (SDL_GetRendererOutputSize(renderer,&w,&h) || w<=0 || h<=0) return false;
        if (width!=w || height!=h) {
            if (SDL_RenderSetViewport(renderer,nullptr)) return false;
            width=w;
            height=h;
        }
        layout(w,h,view,scale);
        return true;
    }
};

// The locked pointer already starts at the top-left of the requested area.
inline void upload(const SDL_Surface* shadow,SDL_Rect rect,void* pixels,int pitch) {
    const int bpp=shadow->format->BytesPerPixel;
    auto src=static_cast<const Uint8*>(shadow->pixels)+rect.y*shadow->pitch+rect.x*bpp;
    auto dst=static_cast<Uint8*>(pixels);
    if (pitch==shadow->pitch && !rect.x && rect.w==shadow->w) {
        SDL_memcpy(dst,src,size_t(pitch)*rect.h);
    } else {
        for (int i=0;i<rect.h;++i)
            SDL_memcpy(dst+i*pitch,src+i*shadow->pitch,rect.w*bpp);
    }
}
}
