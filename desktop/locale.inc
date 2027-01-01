#ifdef __SWITCH__
    if (Language::GetLanguage()==Language::English) {
        extern const WCHAR* nxTutorial(UINT,UINT*);
        if (auto text=nxTutorial(eMessageID,pdwLen)) return text;
    }
#endif
    if (Language::GetLanguage()==Language::Russian) {
#ifdef __SWITCH__
        static std::map<UINT,bool> custom;
#endif
        static const auto ru = [] {
            // Keep the interface dictionary in static storage, off the startup stack.
            static const struct { UINT id; const WCHAR* text; } entries[] = {
#include "translations.inc"
            };
            std::map<UINT,WSTRING> result;
            for (const auto& entry : entries)
                result.emplace_hint(result.end(),entry.id,entry.text);
            auto load=[&](const WSTRING& path,bool campaign) {
#ifdef __SWITCH__
                std::ifstream input(UnicodeToUTF8(path).c_str());
#else
                std::ifstream input(path.c_str());
#endif
                std::string row;
                while (std::getline(input,row)) {
                    if (row.compare(0,3,"\xef\xbb\xbf")==0) row.erase(0,3);
                    if (!row.empty() && row.back()=='\r') row.pop_back();
                    const size_t tab=row.find('\t');
                    if (!tab || tab>5 || row.find_first_not_of("0123456789")!=tab) continue;
                    const UINT id=atoi(row.c_str());
                    if (!id || id>=10000 || tab+1>=row.size()) continue;
                    if (campaign && (id<5001 || id>8225)) continue;
                    auto value=row.substr(tab+1);
                    if (campaign) {
                        for (size_t pos=0;(pos=value.find("\\n",pos))!=std::string::npos;pos+=2)
                            value.replace(pos,2,"\r\n");
                    }
                    WSTRING text;
                    if (value.find('\0')!=std::string::npos || !UTF8ToUnicode(value.c_str(),text) || text.empty()) continue;
                    result[id]=text;
#ifdef __SWITCH__
                    if (!campaign) custom[id]=true;
#endif
                }
            };
            extern bool isClassic();
            if (!isClassic()) load(CFiles::GetResPath()+L"\\ru-tss.tsv",true);
            load(CFiles::GetResPath()+L"\\ru.tsv",false);
            return result;
        }();
#ifdef __SWITCH__
        extern const WCHAR* nxTutorial(UINT,UINT*);
        if (!custom.count(eMessageID))
            if (auto text=nxTutorial(eMessageID,pdwLen)) return text;
#endif
        auto it=ru.find(eMessageID);
        if (it!=ru.end()) {
            if (pdwLen) *pdwLen=it->second.size();
            return it->second.c_str();
        }
    }
