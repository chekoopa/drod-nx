        // Legacy hold.dat could retain only the numeric KDD style. For
        // earlier imports, resolve the exact hold revision and room without
        // changing IDs, progress, or any populated style.
        if (this->style.empty() && this->dwRoomID>10438) {
            static const auto styles=[] {
                std::map<std::string,WSTRING> result;
                FILE* f=fopen("Data/Homemade/styles.tsv","rb");
                if (!f) return result;
                char line[320];
                while (fgets(line,sizeof line,f)) {
                    char* tab=strchr(line,'\t');
                    if (!tab) continue;
                    *tab++=0;
                    tab[strcspn(tab,"\r\n")]=0;
                    if (*tab) result[line]=UTF8ToUnicode(tab);
                }
                fclose(f);
                return result;
            }();
            c4_View levels,holds;
            const UINT li=LookupRowByPrimaryKey(this->dwLevelID,V_Levels,levels);
            if (!styles.empty() && li!=ROW_NO_MATCH) {
                const UINT hi=LookupRowByPrimaryKey(UINT(p_HoldID(levels[li])),V_Holds,holds);
                if (hi!=ROW_NO_MATCH) {
                    char key[80];
                    snprintf(key,sizeof key,"%u %u %u %u %u",UINT(p_GID_Created(holds[hi])),
                        UINT(p_LastUpdated(holds[hi])),UINT(p_GID_LevelIndex(levels[li])),
                        this->dwRoomX,this->dwRoomY%100);
                    auto it=styles.find(key);
                    if (it!=styles.end()) this->style=it->second;
                }
            }
            if (this->style.empty()) AsciiToUnicode("City",this->style);
        }
