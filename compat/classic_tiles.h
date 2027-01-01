#pragma once

// Russian KDD 2.0.15.1 has only three complete sets of textures. Prefer
// the style used by adjacent rooms on the same level. Fortress has no
// such neighbour, so use the stone walls of Foundation.
inline const char* kddStyle(const std::string& name) {
    if (name=="City" || name=="Swamp") return "Deep Spaces";
    if (name=="Forest") return "Iceworks";
    if (name=="Greenhouse" || name=="Caldera" || name=="Fortress")
        return "Foundation";
    return nullptr;
}

// The last eight columns of rows 35..37 (zero based) in GeneralTiles
// contain two spider poses and the awake eye, all starting at north.
// 5.2 reused their old IDs for green serpents and the Aumtlich.
inline unsigned kddGeneralTile(unsigned id) {
    if (id>=1217 && id<=1224) return TI_SPIDER_N + (id-1217);
    if (id>=1225 && id<=1232) return TI_SPIDER_AN + (id-1225);
    if (id>=1233 && id<=1240) return TI_EYE_WN + (id-1233);
    return id;
}
