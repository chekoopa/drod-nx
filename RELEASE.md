# DROD-NX 0.9.39 for Nintendo Switch — release candidate

Play King Dugan’s Dungeon in Classic, or choose between KDD and The Second Sky in Expanded. Both editions run under Horizon OS and can share a microSD card. Each has its own hbmenu icon, settings, saves and backups.

**Both editions require your own King Dugan’s Dungeon files.** Import has been tested with English Linux 2.0.16 and Russian 2.0.15.1. English gameplay on Switch still needs testing. Game files and the optional Russian TSS campaign translation are supplied separately by the player.

## What changed

The English side panels now spell out Minus, Up / Down and Left / Right because the Linux font lacks these symbols. Setup supports English and Russian. The active KDD profile determines the game language.

To update 0.9.38 in the same language, replace just the NRO in each installed game folder. To switch languages or correct an English import from 0.9.36 or 0.9.37, back up the entire installation and use a clean folder. See the [installation guide](SETUP.en.md).

## What to download

Use **`DROD-NX-Setup-0.9.39-win64.zip`** on Windows 10 or 11 x64. It includes both 0.9.39 NROs, a converter, source code and license notices.

1. Extract the Windows kit and run `DROD-NX-Setup.exe`.
2. Select your KDD folder. For Classic, provide the small Caravel message database available through **Get from GitHub...**. For Expanded, select `Data/drod5_0.dat` from your installed copy of The Second Sky. You can select both.
3. Choose a new ZIP filename and click **Create ZIP**. For a fresh installation, extract the generated ZIP to the root of your microSD card.
4. Start **DROD** or **DROD Expanded** from hbmenu in full-memory application mode.

Keep the generated card ZIP private. The source archives alone do not contain a playable installation.

## Playing on Switch

- Move one square with the left stick or D-pad. Hold ZR with a direction to walk, or tap ZL for one extra step.
- Turn with L and R, wait with A, undo with X and restart with Y. The button assignments can be changed.
- Enable **Swipe to step** on the Nintendo Switch settings tab to move and turn using the side panels.
- The default backup schedule keeps one daily copy per edition.

## Compatibility

Setup accepts the tested database revisions only. PC saves are left on the PC. Custom holds using MP3 audio may play without those tracks. If you run into trouble, include your edition, the screen or room, and the steps that reproduce the problem. Keep game databases and private saves out of public reports.

## Verify the Windows kit

Run `Get-FileHash .\DROD-NX-Setup-0.9.39-win64.zip -Algorithm SHA256` in PowerShell. The expected SHA-256 is

```text
486a8bd1ed5849141734130c93242103eec16738cc3a60478e57081e41527c88
```

DROD-NX is an unofficial port. Deadly Rooms of Death is by Caravel Software.
