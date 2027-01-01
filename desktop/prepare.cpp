#include <mk4.h>
#include <cstdio>

#include <mk4io.h>
#include "styles.h"
#include <windows.h>

// Keep source strings local to the installed game. Empty fields use the built-in
// translation or, when one is unavailable, the original database string.
static bool translationSheet() {
    c4_Storage db("../Data/drod5_0.dat",0);
    c4_View texts=db.View("MessageTexts");
    FILE* out=fopen("../Data/ru.tsv","ab");
    if (!out) return false;
    for (int i=0;i<texts.GetSize();++i) {
        int id=c4_IntProp("MessageID")(texts[i]);
        if (id<5000 || id>=10000 || c4_IntProp("LanguageCode")(texts[i])!=1) continue;
        c4_Bytes b=c4_BytesProp("MessageText")(texts[i]);
        if (b.Size()<2) continue;
        std::wstring w(b.Size()/2,0);
        memcpy(&w[0],b.Contents(),w.size()*2);
        for (auto& ch:w) if(ch=='\n' || ch=='\r' || ch=='\t') ch=' ';
        if (!w[0]) continue;
        std::string utf8(3*w.size()+1,0);
        if (!WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,&utf8[0],utf8.size(),nullptr,nullptr)) {
            fclose(out);
            return false;
        }
        fprintf(out,"\n# %s\n%d\t\n",utf8.c_str(),id);
    }
    return fclose(out)==0;
}

// Serialize to new files so discarded PC saves don't remain in unused pages.
static bool writeClean(c4_Storage& db, const char* path) {
    FILE* f=fopen(path,"wb");
    if (!f) return false;
    c4_FileStream stream(f);
    db.SaveTo(stream);
    bool ok=!ferror(f);
    return fclose(f)==0 && ok;
}

int main(int argc, char** argv) {
    if (argc==2 && !strcmp(argv[1],"sheet")) return translationSheet()?0:8;
    c4_Storage texts("text.dat", 1), data("data.dat", 1), holds("hold.dat", 1);
    c4_View messages = texts.View("MessageTexts"), sounds = data.View("Data");
    c4_View lines = holds.View("Speech"), rooms = holds.View("Rooms");
    c4_View textIDs = texts.View("IncrementedIDs"), dataIDs = data.View("IncrementedIDs");
    c4_IntProp mid("MessageID"), tid("MessageTextID"), id("DataID");
    const bool clean=argc==3 && !strcmp(argv[2],"clean");
    // The UI prefix varies by localization. Keep the known campaign layout
    // and discard the player names and demos appended by the PC game.
    // The last shipped text is the single entrance of hold 10004.
    // Linux 2.0.16 has four extra messages before it. In Russian 2.0.15.1
    // those same IDs can contain private player details.
    c4_View campaigns=holds.View("Holds");
    int last=0;
    for (int i=0;i<campaigns.GetSize();++i) {
        if (c4_IntProp("HoldID")(campaigns[i])!=10004) continue;
        c4_View entrances=c4_ViewProp("Entrances")(campaigns[i]);
        if (last || entrances.GetSize()!=1) return 11;
        last=c4_IntProp("DescriptionMessageID")(entrances[0]);
    }
    if (last!=10749 && last!=10753) return 11;
    const int count=last-10000;
    int first=0;
    while (first<messages.GetSize() && mid(messages[first])<10000) ++first;
    if (messages.GetSize()-first<count ||
        rooms.GetSize()!=438 || sounds.GetSize()!=627 ||
        lines.GetSize()!=566 || textIDs.GetSize()!=1 || dataIDs.GetSize()!=1) return 1;
    c4_IntProp language("LanguageCode");
    const int lang=language(messages[first]);
    if ((lang!=1 && lang!=3) || (last==10753 && lang!=1)) return 10;
    for (int i=0;i<count;++i)
        if (mid(messages[first+i])!=10001+i || language(messages[first+i])!=lang) return 4;
    if (mid(lines[lines.GetSize()-1])!=last-1) return 11;
    for (int i=0;i<lines.GetSize();++i)
        if (mid(lines[i])<10001 || mid(lines[i])>=last) return 11;
    if (!clean && messages.GetSize()-first!=count && messages.GetSize()-first!=count+10) return 1;
    if (clean) {
        c4_View saves=holds.View("SavedGames"), demos=holds.View("Demos");
        c4_View counters=holds.View("IncrementedIDs");
        c4_IntProp save("SavedGameID"), demo("DemoID"), seq("ShowSequenceNo");
        if (saves.GetSize()<5 || demos.GetSize()<5 || counters.GetSize()!=1) return 9;
        for (int i=0;i<5;++i) {
            if (save(saves[i])!=10001+i || demo(demos[i])!=10001+i ||
                save(demos[i])!=10001+i || seq(demos[i])!=i+1 ||
                c4_IntProp("DescriptionMessageID")(demos[i])!=10565+i) return 9;
        }
        saves.SetSize(5);
        demos.SetSize(5);
        save(counters[0])=10005;
        demo(counters[0])=10005;
        messages.SetSize(first+count);
        mid(textIDs[0])=10000+count;
    }
    if (argc>=2 && !strcmp(argv[1],"classic") && !exportStyles(sounds)) return 6;
    for (int i=0; i<sounds.GetSize(); ++i) {
        if (id(sounds[i])!=i+1) return 2;
        id(sounds[i])=10001+i;
    }
    id(dataIDs[0])=10000+sounds.GetSize();
    for (int i=0; i<lines.GetSize(); ++i) {
        int n=id(lines[i]);
        if (n<0 || n>sounds.GetSize()) return 3;
        if (n) id(lines[i])=10000+n;
    }
    for (int i=0; i<rooms.GetSize(); ++i) {
        const int n=id(rooms[i]);
        if (n<0 || n>sounds.GetSize()) return 7;
        if (n) id(rooms[i])=10000+n;
    }
    // Interface IDs are version-specific. Only carry over the campaign text.
    messages.RemoveAt(0,first);
    for (int i=0; i<messages.GetSize(); ++i) {
        if (mid(messages[i])<10001) return 4;
        tid(messages[i])=10001+i;
    }
    tid(textIDs[0])=10000+messages.GetSize();
    if (clean)
        return writeClean(texts,"text.clean") && writeClean(holds,"hold.clean") && data.Commit() ? 0 : 5;
    return texts.Commit() && data.Commit() && holds.Commit() ? 0 : 5;
}
