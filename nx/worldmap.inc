#include "focus.h"

// Build the list only after both icon vectors have finished growing.
void CWorldMapWidget::nxPrepareMap() {
    auto add=[&](const WorldMapIconUI& icon, int width, int height) {
        if (!width || !height) return;
        nxPlaces.push_back({&icon, {int(icon.xPos),int(icon.yPos),width,height}});
        if (!pHighlightedIcon || (pHighlightedIcon->displayFlags==ScriptFlag::WMI_LOCKED &&
                icon.displayFlags!=ScriptFlag::WMI_LOCKED)) pHighlightedIcon=&icon;
    };
    for (const auto& icon:icons)
        add(icon,CBitmapManager::CX_TILE,CBitmapManager::CY_TILE);
    for (const auto& image:mapImages)
        if (image.selectable) add(image.icon,image.width,image.height);
}

SDL_Rect CWorldMapWidget::nxMapRect() const {
    for (const auto& place:nxPlaces)
        if (place.icon==pHighlightedIcon) return place.rect;
    return {};
}

bool CWorldMapWidget::nxMapKey(SDL_Keycode key) {
    const int dx=(key==SDLK_RIGHT)-(key==SDLK_LEFT);
    const int dy=(key==SDLK_DOWN)-(key==SDLK_UP);
    const int step=(key==SDLK_F14 || key==SDLK_F16)-(key==SDLK_F13 || key==SDLK_F15);
    if (!dx && !dy && !step && key!=SDLK_RETURN) return false;
    const int count=int(nxPlaces.size());
    if (!count) return true;
    int index=0;
    while (index<count && nxPlaces[index].icon!=pHighlightedIcon) ++index;
    if (index==count) index=0;
    if (key==SDLK_RETURN) {
        pClickedIcon=nxPlaces[index].icon;
        if (auto host=GetEventHandlerWidget()) host->OnSelectChange(GetTagNo());
        return true;
    }
    const auto r=nxPlaces[index].rect;
    const FocusRect origin{r.x,r.y,r.w,r.h};
    int target=(index+count+(step ? step : dx+dy))%count;
    if (!step) {
        int64_t best=INT64_MAX;
        for (int i=0;i<count;++i) {
            const auto b=nxPlaces[i].rect;
            const auto score=origin.score({b.x,b.y,b.w,b.h},dx,dy);
            if (score<best) { best=score; target=i; }
        }
    }
    if (pHighlightedIcon!=nxPlaces[target].icon) {
        pHighlightedIcon=nxPlaces[target].icon;
        g_pTheSound->PlaySoundEffect(SEID_WORLDMAP_CLICK);
        RequestPaint();
    }
    return true;
}
