<p align="center"><a href="https://recomp-persona-5.github.io/"><img src="https://cdn2.steamgriddb.com/hero_thumb/d346c2bc24a74cc35bc7c84444da4925.jpg" alt="Persona 5 Recomp" width="100%" /></a></p>

<p align="center">
  <img src="https://cdn2.steamgriddb.com/thumb/1266ec139fca80cab1939250958861b0.jpg" alt="Persona 5 cover art" width="230" />
  <br /><sub>Artwork © ATLUS / SEGA. Banner uploaded by <a href="https://www.steamgriddb.com/hero/16019">SirNinja</a>, cover by <a href="https://www.steamgriddb.com/grid/81216">Sapphyrre</a>, on SteamGridDB.</sub>
</p>

<p align="center"><b>Persona 5 (PS3) as a native Windows game, no emulator.</b></p>

<p align="center"><a href="https://recomp-persona-5.github.io/">Website</a> · <b>English</b> · <a href="README.fr.md">Français</a></p>

<p align="center">
  <a href="#buy-the-official-games">Buy the games</a> ·
  <a href="#install">Install</a> ·
  <a href="#platforms">Platforms</a> ·
  <a href="#where-the-game-stands">Status</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#settings">Settings</a> ·
  <a href="#saves">Saves</a> ·
  <a href="#something-is-wrong">Something is wrong</a>
</p>

<p align="center">
  <a href="https://github.com/Recomp-Persona-5/Persona5-Recomp/releases"><img src="https://img.shields.io/badge/Download-releases-d8101c?style=for-the-badge&amp;labelColor=111111" alt="Download" /></a>
  <a href="docs/PLATFORMS.md"><img src="https://img.shields.io/badge/Windows-beta-d8101c?style=for-the-badge&amp;labelColor=111111" alt="Windows" /></a>
  <a href="docs/PLATFORMS.md"><img src="https://img.shields.io/badge/Steam%20Deck%20%7C%20Linux-experimental-777777?style=for-the-badge&amp;labelColor=111111" alt="Steam Deck, Linux" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/licence-MIT-ffffff?style=for-the-badge&amp;labelColor=111111" alt="MIT licence" /></a>
</p>

<p align="center">
  <a href="https://recomplauncher.com/game/persona5-recomp"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>

The game's PS3 code is converted to C++, then compiled for Windows. Graphics go through Direct3D 12.

The game is not included: you need your own European disc (`BLES02247`). Other versions are not supported.

This is an unofficial fan project, not affiliated with ATLUS, SEGA or Sony: see the [legal notice](docs/LEGAL.md).

## Buy the official games

If you like Persona 5, support its creators:

| Game | Platform | Official store |
|---|---|---|
| Persona 5 Royal | PC | [Steam](https://store.steampowered.com/app/1687950/Persona_5_Royal/) |
| Persona 5 Royal | PS4, PS5 | PlayStation Store: [US](https://store.playstation.com/en-us/concept/10002771), [UK](https://store.playstation.com/en-gb/concept/10002771) |
| Persona 5 Royal | Xbox, PC | [Xbox](https://www.xbox.com/en-US/games/store/p/9NZDHXL9SJJ8) |
| Persona 5 Royal | Nintendo Switch | [Nintendo](https://www.nintendo.com/us/store/products/persona-5-royal-switch/) |
| Persona 5 | PS4 | PlayStation Store: [US](https://store.playstation.com/en-us/product/UP2611-CUSA05877_00-P5PS4ULTIMATE001), [UK](https://store.playstation.com/en-gb/product/EP4062-CUSA06638_00-PERSONA512345678) |

Checked on 2 January 2027. These versions do not work with this project, which only reads the PS3 disc.

## Install

You need:

- Windows 10 or 11, 64-bit, with an AVX2 processor and a Direct3D 12 graphics card
- 40 GB of free space, on top of the ISO
- a **decrypted** ISO of your disc

1. Download `Persona5Recomp-...-Windows-x64.zip` from the [releases](https://github.com/Recomp-Persona-5/Persona5-Recomp/releases).
2. Unzip it into a folder with a short path, such as `D:\P5`.
3. Open `Persona5Recomp-Launcher.exe`, click **Install** and choose your ISO.
4. When it is done, click **Play**.

The game is also on [RecompLauncher](https://recomplauncher.com/game/persona5-recomp), which downloads it and keeps it up to date.

The program is not signed, so Windows may ask you to confirm: "More info", then "Run anyway".

The game is compiled on your PC from your own disc: allow 15 minutes to over an hour. The tools (about 1 GB) are downloaded for you. Nothing is installed into Windows, everything stays in the `travail` folder. After an update, do step 3 again with the same ISO, otherwise the old game stays in place. If it gets interrupted, do step 3 again: it resumes.

On first launch the game installs its data (4.7 GB): the screen can stay black for a few minutes.

<details>
<summary>Without the launcher, from the repository</summary>

You also need [Git](https://git-scm.com/download/win).

```powershell
git clone https://github.com/Recomp-Persona-5/Persona5-Recomp
cd Persona5-Recomp
powershell -ExecutionPolicy Bypass -File installer.ps1 -Iso "D:\Persona 5.iso"
```

To play, open `travail\jeu\LANCER.bat`.

</details>

## Platforms

| Platform | State |
|---|---|
| Windows 10 and 11 | available, in beta |
| Steam Deck and Linux | experimental through Proton, not tried on a real machine yet |
| Mac | not available |
| Android | not available |

How to try it, and what is missing: [Platforms](docs/PLATFORMS.md). A file for Mac or Android that carries this project's name does not come from us.

## Where the game stands

The intro, the menus and the beginning of the game work. Nobody has finished it yet: expect bugs, and keep several saves.

The game runs at 60 FPS, at the PS3's speed. If your PC cannot hold 60 FPS the game slows down: choose 30 in the F1 menu, then restart. The table shows the frame rate without a limit.

| Scene | Ryzen 5 5500, RX 7600 | Ryzen 7 9700X, RTX 5060 Ti |
|---|---|---|
| Main menu | 85 to 92 FPS | 94 to 110 FPS |
| First palace | 90 FPS | not tested |
| Tokyo (Yongen-Jaya) | 54 to 89 FPS | 84 to 107 FPS |

Other PCs, and how to measure and share yours: [FPS by PC](docs/FPS.md).

## Controls

| PS3 pad | Keyboard |
|---|---|
| Cross, circle, square, triangle | Z, X, A, S |
| D-pad and left stick | arrow keys |
| Right stick (camera) | I, J, K, L |
| L1, R1 | Q, W |
| L2, R2 | 1, 2 |
| Start, Select | Enter, Tab |

| Key | Effect |
|---|---|
| F1 or M, or L3 + R3 on a pad | settings menu |
| F3 | shows or hides the FPS counter |
| F11 | full screen or window |
| Escape twice in a row | closes the game, without saving |

The game reads Xbox, PlayStation and Switch pads, and most others, over USB or Bluetooth. The keyboard always works beside them. Close DS4Windows if it is running: it is no longer needed.

An unknown pad is given a common layout, which may be wrong. If so, add its line to `travail\jeu\gamecontrollerdb.txt`, or open an issue with the pad's name, shown at the bottom of the F1 menu.

## Trophies

The F1 menu lists the game's 49 trophies, and a notice appears when you earn one. Started from RecompLauncher, they count as achievements too, except the platinum. They are kept in `travail\jeu\gamedata\trophies`.

## Settings

Press **F1** while playing (or **M**, if F1 is a volume key on your laptop). The choices are kept in `travail\jeu\REGLAGES.txt`, one per line. Only the frame rate and the logos wait for the next start.

| Line | Effect |
|---|---|
| `RSX_DISPLAY=windowed` | `windowed`, or `borderless` for full screen |
| `RSX_SCALE=1` | resolution: `1` is 720p, `1.5` is 1080p, `2` is 1440p, `3` is 4K |
| `P5_FPS=60` | `60`, or `30` as on PS3; the game speed is the same |
| `RSX_VSYNC=1` | v-sync: `1` or `0` |
| `RSX_AA=0` | edge smoothing: `0` or `fxaa` |
| `P5_VOLUME=100` | volume, from `0` to `100` |
| `P5_VIBRATION=1` | pad rumble: `1` or `0` |
| `P5_OVERLAY=1` | FPS counter: `1` or `0` |
| `P5_AUTOBOOT=1` | `1` goes straight to the menu, `0` shows the logos and the intro |

Running the installer again keeps your settings.

## Saves

They are in `travail\jeu\hdd0\home\00000001\savedata`. Copy that folder before changing version.

## Something is wrong

- **The ISO is refused:** it is probably still encrypted. It has to be decrypted with your disc's key.
- **The installer stops:** run it again, it resumes.
- **The game crashes:** open an [issue](https://github.com/Recomp-Persona-5/Persona5-Recomp/issues) with your graphics card, where it crashed and the files from `travail\jeu\logs`. English is fine. Do not send any game file.

## Credits and licence

- [Gappy05](https://github.com/Gappy05): project lead
- [chenetulipe](https://github.com/chenetulipe): Windows build and installer
- Claude (Anthropic): code and fixes
- [ps3recomp-ce](https://github.com/dysasm/ps3recomp-ce): recompilation toolkit, MIT licence, Copyright (c) 2026 Ned Heller / sp00nznet and the ps3recomp-ce Contributors
- [SDL](https://github.com/libsdl-org/SDL) and [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB): controllers, zlib licence
- [Persona2-PSP-Recomp](https://github.com/Saumayd/Persona2-PSP-Recomp): inspiration for this page

The code in this repository is under the [MIT licence](LICENSE). Persona 5, its cover art and its characters belong to ATLUS and SEGA. This project is not affiliated with either: see the [legal notice](docs/LEGAL.md).
