#include <string>
#include <map>
#include <cstring>

// Export only named KDD graphics. The names used on disk are from this allowlist.
static bool writeBlob(const std::string& path, c4_Bytes b) {
    FILE* f=fopen(path.c_str(),"wb");
    if (!f) return false;
    bool ok=fwrite(b.Contents(),1,b.Size(),f)==size_t(b.Size());
    return fclose(f)==0 && ok;
}
static bool exportStyles(c4_View data) {
    std::map<std::wstring,std::string> files{{L"GeneralTiles","GeneralTiles"}};
    const char* names[]={"Foundation","DeepSpaces","Iceworks"};
    for (int i=0;i<3;++i)
        for (std::string suffix: {"Tiles","PitsideSmall","Pitside","Wall","Pit","Mosaic","Floor","Alt","Dirt","Grass","Road"})
            files[L"Style"+std::to_wstring(i+1)+std::wstring(suffix.begin(),suffix.end())]=names[i]+suffix;
    for (int i=0;i<data.GetSize();++i) {
        c4_Bytes bytes=c4_BytesProp("DataNameText")(data[i]);
        if (bytes.Size()<2) continue;
        std::wstring name(bytes.Size()/2,0);
        memcpy(&name[0],bytes.Contents(),name.size()*2);
        while (!name.empty() && !name.back()) name.pop_back();
        auto it=files.find(name);
        if (it==files.end()) continue;
        std::string base="../Data/Bitmaps/"+it->second;
        c4_Bytes raw=c4_BytesProp("RawData")(data[i]);
        if (!raw.Size() || !writeBlob(base+(raw.Contents()[0]==137?".png":".jpg"),raw)) return false;
        if (name.find(L"Tiles")!=std::wstring::npos) {
            c4_Bytes tim=c4_BytesProp("TimData")(data[i]);
            if (!tim.Size() || !writeBlob(base+".tim",tim)) return false;
        }
        files.erase(it);
    }
    return files.empty();
}
