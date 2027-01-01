# DROD-NX

[Русский](README.ru.md) · [Installation](SETUP.en.md) · [Установка](SETUP.md) · [Release notes](RELEASE.md)

Play **Deadly Rooms of Death** on Nintendo Switch under Horizon OS. This unofficial port supports Joy-Con, touch controls and separate saves for Classic and Expanded.

**Both editions require your own copy of King Dugan’s Dungeon (KDD).** Import has been tested with English Linux 2.0.16 and Russian 2.0.15.1. [English gameplay on Switch](KDD-EN.md) still needs testing. The active KDD profile determines the game language. The [setup guide](SETUP.en.md) covers installation and switching languages.

| hbmenu | Edition | What you can play | Additional input |
|---|---|---|---|
| <img src="nx/drod.jpg" width="72" alt="Orange arch"> | **Classic** | KDD with its original menu | Small [Caravel message database](https://raw.githubusercontent.com/CaravelGames/drod/3cd4e847d7efeaf88c303b319d413fb8a68f3954/Data/drod5_0.dat) |
| <img src="nx/drod-expanded.jpg" width="72" alt="Turquoise arch"> | **Expanded** | Choose KDD or The Second Sky at startup, or load a compatible custom hold | Your installed copy of The Second Sky (TSS) |

## Get started

1. On Windows 10 or 11 x64, unpack the **Setup 0.9.39** kit and run `DROD-NX-Setup.exe`. If you have the source tree only, [build Setup](#build-from-source) first.
2. Select your KDD folder, supply the data for one or both editions and create a ZIP.
3. Extract the generated ZIP to the root of your microSD card. Launch **DROD** or **DROD Expanded** from hbmenu in full-memory application mode.

Setup includes both NROs (0.9.39). You supply the campaigns, game assets and any TSS translation. Keep the ZIP generated from your game files private.

## Controls

| During play | Default input |
|---|---|
| Take one step, including diagonals | Tilt the left stick or press the D-pad, then release |
| Keep walking | Hold a direction and ZR |
| Take one more step | Hold a direction and tap ZL |
| Turn the sword | L counterclockwise, R clockwise |
| Wait, undo, restart | A, X, Y respectively |
| Show statistics | Minus |
| Open the menu | B or Plus |

In menus, press **A** to select and **B** to go back. The right stick moves the pointer. ZR clicks and ZL right-clicks.

For touch movement, enable **Swipe to step** on the Nintendo Switch settings tab. Swipe from either side panel to step. Tap the left or right panel to turn the sword in that direction. Each turn costs one move.

## Build from source

Use PowerShell 7, Python 3.11, `curl.exe` and Docker with Linux containers. Run the following from the repository root.

```powershell
./nx/build.ps1 -Cache ./cache
```

The script uses the pinned devkitPro image and checks the SHA-256 of SDL2_mixer 2.0.4. For an offline build, cache the image and put the original SDL2_mixer archive at `cache/mixer204.tgz` first. The container runs without network access. The outputs are `nx/out/drod.nro` and `nx/out/drod-expanded.nro`.

To build the Windows installer, use 64-bit CPython with Tk, PyInstaller and MSYS2 MinGW64 at `C:\msys64`. The tested versions are CPython 3.11.5, Tk 8.6.12 and PyInstaller 6.1.0.

```powershell
./nx/build_installer.ps1 -Cache ./cache
```

Run `nx/out/DROD-NX-Setup.exe` to prepare your card. For a clean checkout, `sha256sum -c SHA256SUMS` verifies the source snapshot. The [source inventory](README.ru.md#происхождение-и-изменения) lists upstream revisions.

## Credits and licensing

Deadly Rooms of Death is by Caravel Software. The [engine and its modifications](licenses/src-MPL-1.1%20with%20DROD%20Exhibit%20A.txt) use MPL 1.1. The independent port code, tools and original hbmenu icons use the [MIT license](LICENSE-MIT). Game assets, translations and third-party components are outside that grant. See the [notices and pending review items](licenses/INDEX.md).
