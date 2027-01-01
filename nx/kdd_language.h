#pragma once
#include <mk4.h>

// Read the installed profile after recovery. An update may have staged an
// unrelated new seed in Data/Initial. Never open that seed in preference to
// the player's actual campaign, or infer the language from a font filename.
inline bool nxEnglishProfile(const char* path) {
    c4_Storage db(path,0);
    c4_View texts=db.View("MessageTexts");
    c4_IntProp id("MessageID"), lang("LanguageCode");
    for (int i=0;i<texts.GetSize();++i)
        if (id(texts[i])==10006) return lang(texts[i])==1;
    return false;
}
