# Install DROD-NX on Nintendo Switch

[Русский](SETUP.md) · [Controls](README.md#controls)

Use a Windows 10 or 11 x64 PC and a Switch that can launch NRO files from hbmenu. Allow about **1.5 GB** of free space on the drive where you will create the ZIP. Close the PC game first.

## Choose your game files

Both editions use **King Dugan’s Dungeon**. Import has been tested with English Linux 2.0.16 and Russian 2.0.15.1. Select the folder containing `drod2_0.dat`, `data.dat`, `text.dat`, `Bitmaps`, `Fonts` and `Sounds`. The English Linux files can be copied to Windows. Keep the original `drod.ini` and `Help` folder with them. PC progress stays on the PC.

The two additional databases share the name `drod5_0.dat`. Setup checks the contents by SHA-256. Renaming a file from another edition will not work.

| Edition | Where to find the file | Exact size |
|---|---|---:|
| Classic | [Caravel’s message database](https://raw.githubusercontent.com/CaravelGames/drod/3cd4e847d7efeaf88c303b319d413fb8a68f3954/Data/drod5_0.dat) | 431,723 bytes |
| Expanded | `Data/drod5_0.dat` from your TSS installation | 424,134,620 bytes |

Classic works without TSS. You can also use a previous Classic installation ZIP, the file at `switch/drod/Data/drod5_0.dat` on your card, or Caravel’s original source ZIP or tar.gz. The source snapshot bundled with this port omits the database.

Expanded works without the small Classic database. Setup also copies `.hold` files from the `Homemade` folder next to the selected TSS database.

## Create the card ZIP

1. Extract the Windows kit and open `DROD-NX-Setup.exe`. The prebuilt utility works offline with local inputs and requires neither Python nor Docker.
2. Setup follows the Windows language. Run `DROD-NX-Setup.exe --en` for English or `--ru` for Russian. Click **Browse...** next to **KDD** and select your folder.
3. Fill in **Classic**, **Expanded**, or both. Leave the unwanted edition blank. **Get from GitHub...** asks for confirmation before opening the Classic database in your browser. Save it, then use **Browse...** to select it.
4. In **Output**, choose a new ZIP filename on your PC. Setup refuses to overwrite an existing ZIP.
5. Click **Create ZIP** and wait for **Done**. The generated ZIP contains your game data. Keep it private.

## Install or update

Close the Switch game. Back up the existing game folders on your PC before updating. Merge the generated `switch` folder into the root of the microSD card. Preserve `profile`, `backups`, and personal translation files. Avoid mirroring tools that delete files missing from the ZIP.

```text
switch/
  drod/
    drod.nro
    Data/
  drod-expanded/
    drod-expanded.nro
    Data/
```

Only the selected editions appear. Launch **DROD** (orange) or **DROD Expanded** (turquoise) in full-memory application mode from hbmenu. Each edition creates its own profile on first launch. By default, the game keeps one daily backup.

- **Updating 0.9.38 in the same language?** Replace only the NRO in each installed folder. This also works for Russian KDD from 0.9.32, 0.9.34, 0.9.36 or 0.9.37.
- **Changing languages or using English KDD imported with 0.9.36 or 0.9.37?** Back up the entire game folders and install a fresh ZIP into empty folders or on a separate card. The game reads the active profile's KDD language. Older English imports lack four campaign messages. See the [English KDD notes](KDD-EN.md).
- **Using a TSS translation?** Russian profiles can load your own dictionary at `switch/drod-expanded/Data/ru-tss.tsv`. The port includes Russian UI text. Campaign translations are separate.

## Command line

Run these examples from the folder containing Setup in PowerShell. Adjust the input paths and use a new output name. Piping to `Out-Null` makes PowerShell wait for the windowed program. Exit code 0 means the ZIP passed verification.

```powershell
# Classic only
& .\DROD-NX-Setup.exe --kdd 'C:\Games\KDD' --classic 'C:\Games\Classic\drod5_0.dat' --output '.\Classic.zip' | Out-Null
$LASTEXITCODE

# Both editions
& .\DROD-NX-Setup.exe --kdd 'C:\Games\KDD' --classic 'C:\Games\Classic\drod5_0.dat' --tss 'C:\Games\TSS\Data\drod5_0.dat' --output '.\Both.zip' | Out-Null
$LASTEXITCODE
```

For Expanded only, omit `--classic` and its argument. For Classic, `--classic` can also point to the root of an existing microSD installation.

## Troubleshooting

| Symptom | Check |
|---|---|
| Setup cannot find KDD | Look for `drod2_0.dat`, `data.dat`, and `text.dat` in the same `Data` folder. |
| Setup rejects the database | Check the edition and byte count above. Only the tested hashes are accepted. |
| The game returns to hbmenu | Use application mode with full memory. Check that the NRO and its matching `Data` folder are side by side. |
| Your profile is missing | Preserve any remaining profile and backups on a PC. If a backup exists, hold Minus during launch to open recovery. |

Before using or redistributing Setup, review “Additional Conditions for this Windows binary build” in [Python.txt](licenses/Python.txt) and the [component notices](licenses/INDEX.md).
