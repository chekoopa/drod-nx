# DROD-NX 0.9.39 • English KDD compatibility preview

Import has been tested with **English Linux KDD 2.0.16** and Russian
2.0.15.1. English gameplay on Switch still needs testing. Other releases,
including the demo and KDD 1.x, are unverified.

Version 0.9.39 uses Minus, Up / Down and Left / Right on the side panels
because the Linux font lacks the corresponding symbols. To update a
working 0.9.38 installation, replace only the NRO in each game folder.

If you used Setup 0.9.36 or 0.9.37 with Linux KDD, back up your entire
Switch game folder and install a newly generated ZIP into a clean folder.
The earlier converter omitted three speech texts and the introduction to
the extra campaign. Replacing the NRO alone cannot restore those texts.

## Install

1. Close the PC game. Extract the Windows kit on Windows 10 or 11 x64.
   Run `DROD-NX-Setup.exe --en` to force English in Setup.
2. Browse to your KDD game or Data folder. It needs `drod2_0.dat`,
   `data.dat`, `text.dat`, bitmaps and `Fonts/times.ttf` or `Fonts/tomnr.ttf`.
   Setup copies the font under the name used by the port.
3. For Classic, select the 431,723-byte Caravel message database or a
   previous Classic ZIP. **Get from GitHub** opens the database in your
   browser after confirmation. Save it and select it using **Browse**.
   For Expanded, select the 424,134,620-byte `Data/drod5_0.dat` from
   your TSS installation. Both editions require KDD.
4. Choose a new ZIP filename and click **Create ZIP**. Allow about 1.5 GB
   of temporary space. Keep the generated ZIP private.
5. For a first test, use a separate microSD card with no previous DROD
   profile. Extract the generated ZIP to its root. Start DROD or DROD
   Expanded in full-memory application mode from hbmenu.

The game reads the language of the KDD title in the active Switch profile.
Changing the Setup language or replacing the NRO cannot translate an
existing profile. Back up the entire game folder before changing editions.

Before the profile can be opened, startup errors and the recovery menu
use the console language. Russian consoles show Russian. Other system
languages use English. If Horizon cannot report a language, the game
falls back to Russian. After recovery, the KDD profile determines the
game language. Both choices are recorded in `startup.log` when writable.

To check your backups, hold Minus while launching the game. The newest
valid copy is listed first. Cancel the prompt to leave your profile
untouched. Confirming a backup number replaces your current progress.

## What to check

Look for `KDD language: English` in the game's `startup.log`. Check the
title menu, both tutorials, diagonal movement, the first room, speech,
the manual and a save after relaunching. In Expanded also check the
game chooser and TSS. If conversion fails, record the error code, KDD
version and names and sizes of the three DAT files. Keep saves and
game files out of public reports.

The converter expects 438 rooms, 566 speech records, 627 data records,
five original demos and a consecutive block of 753 campaign messages
for Linux 2.0.16 or 749 for Russian 2.0.15.1. The last entrance description
sets the upper limit so personal data stays out of the ZIP. It rejects incompatible layouts before packaging.
See [component notices](../licenses/INDEX.md) and the additional Windows
conditions in [Python.txt](../licenses/Python.txt).
