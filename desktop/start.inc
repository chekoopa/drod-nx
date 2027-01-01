
            // A deleted player may be retained as a non-local author.
            // The engine restores a valid Startup/PlayerID just after this block.
            UINT player;
            {
                CDb db;
                db.Players.FilterByLocal();
                player = db.Players.GetIDs().getFirst();
            }
            if (!player) {
                CDbPlayer* p = g_pTheDB->Players.GetNew();
                p->NameText = L"Delver";
                p->CNetNameText = p->CNetPasswordText = wszEmpty;
                p->bIsLocal = true;
                string keyboard;
                bool laptop = CFiles::GetGameProfileString(INISection::Localization, INIKey::Keyboard, keyboard) && keyboard=="1";
                for (UINT i = 0; i < InputCommands::DCMD_Count; ++i) {
                    auto key = InputCommands::GetKeyDefinition(i);
                    p->Settings.SetVar(key->settingName, key->GetDefaultKey(laptop));
                }
                if (!p->Update()) { delete p; return 24; }
                player = p->dwPlayerID;
                delete p;
            }
            g_pTheDB->SetPlayerID(player, false);
            g_pTheDB->SetHoldID(10001);
            g_pTheDB->Commit();
            eNextScreen = SCR_Title;
