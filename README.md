<p align="center">
  <img src="launcher_toto/assets/logo.png" alt="TOTO - Prism Arts Rally Collection" width="560">
</p>

# TOTO — Prism Arts Rally Collection

Static recompilation of **Rally de Africa** (SLPS-01601, 1998) and
**Rally de Europe** (SLPS-02679, 2000) for Windows, built on
[PSXRecomp](https://github.com/mstan/psxrecomp) and
[recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui).

> **No game files are included.** This repository contains only TOTO's own
> code and configuration. You must supply your own dumps of the original
> Japanese discs. The game code is translated locally, on your machine,
> from your discs.

<p align="center"><a href="https://www.paypal.com/donate?business=9AU7V4X7P2UEN&no_recurring=0&currency_code=EUR&item_name=To+support+more+projects+and+development+costs.+Anything+helps%2C+even+a+coffee%21+Thanks+from+the+bottom+of+my+heart%21"><img src="https://www.paypalobjects.com/en_US/IT/i/btn/btn_donateCC_LG.gif" alt="Donate with PayPal"></a><br>
<i>Enjoying it? Support the development of this and future projects with a donation, even just a coffee ☕ Thank you from the bottom of my heart ❤️</i></p>

## Features
- Native widescreen (16:9 / 16:10 / 21:9) with real geometry at the sides,
  not a stretched image.
- PGXP precision: no texture warping or polygon seams on the road.
- Extended draw distance (Stock / Extended / Maximum).
- **Cheats** (off by default, Mods > Cheats): the classic CodeBreaker /
  Action Replay codes for each game, as checkboxes. Rally de Africa: max
  Championship points, all secret routes, all cars. Rally de Europe: unlock the
  Africa rally, all Spot Race tracks, all Championship classes, race time held
  at 00:00:00. Rally de Africa also has its own built-in unlock: on the logo
  screen hold Select + Circle + Left + R2 + L2.
- Modern renderer options: internal resolution, VSync, anisotropic filtering,
  texture filtering (Nearest / Bilinear / Stable / xBR) under
  Settings > Display > Image filtering.
- **TOTO.exe** collection launcher: choose the game, and its own settings
  launcher opens next, with a "< TOTO" button (or close the game) to come back and pick the other one.
  Each game keeps its own settings, disc and controls (`build-release\Africa`,
  `build-release\Europe`); memory cards are shared in `saves\`. It can also
  create a desktop shortcut.

## Requirements
- Windows 10/11 x64.
- The retcomm toolchain. `build_windows.bat` offers to download it (about
  200 MB) into the `retcomm-toolchain\` folder the first time; or download
  it yourself (see `retcomm-toolchain\README.txt`). Only needed to build: you
  can delete it afterwards. Advanced: set `TOTO_TOOLCHAIN` to use a toolchain
  installed elsewhere.
- Your own dumps, as `.cue` + `.bin`, in the `dumps\` folder that is already
  in the project (see its README.txt). Keep them after building: the game
  reads them while you play. They are found automatically, even if you
  later rename or move the TOTO folder.
  - `dumps\Rally de Africa (Japan).cue`
  - `dumps\Rally de Europe (Japan).cue`

## Build and play
1. Run `build_windows.bat`. The first run translates both games from your
   discs and compiles them, which takes a while. At the end it cleans up what
   is only needed to build (generated code, build intermediates and the
   toolchain it downloaded, about 1.5 GB) after 20 seconds; press N to keep
   them. Running it again later simply rebuilds from scratch.
2. Run `play.bat`, or `build-release\TOTO.exe`.

## Known issues
- Widescreen only (not in 4:3): a strip about 4 lines tall at the top of the
  picture can show leftover graphics, and small dark wedges can appear on the
  tops of rock walls in the exterior view. Both come from how the framework
  composes the wide picture, not from the game.
- 60 FPS is not available: the game logic runs at 30 Hz and the framework
  version TOTO uses has no working in-between frame generation.

## Optional covers
Box art is not distributed. If you have your own scans, save them as
`covers\africa.png` and `covers\europe.png` (see `covers\README.txt`). They
show up in TOTO.exe and in each game's launcher, with no rebuild. Without
them, TOTO shows plain cards.

## More projects by the same author

* **[SSF2T DOS Edition Remastered](https://github.com/kingpinzero/SSF2T-DOS-Edition-Remastered)**: the forgotten 1995 PC CD-ROM *Super Street Fighter II Turbo*, native on Windows
* **[Pray for Death: Dead Again](https://github.com/kingpinzero/DEADAGAIN)**: the 1996 DOS fighting game, statically recompiled for Windows and Linux
* **[Fightin' Spirit CD32 Remaster](https://github.com/kingpinzero/Fightin-Spirit-Perpetual-Craze)**: Light Shock's Italian cult fighter, native on Windows and Linux
* **[Gekido Collection](https://github.com/kingpinzero/Gekido-Collection)**: *Gekido: Urban Fighters* (PS1) and *Gekido Advance* (GBA), recompiled, with a launcher and extras
* **[KZ Release Tracker](https://github.com/kingpinzero/kz-release-tracker)**: a tiny Windows app that follows the latest releases of the projects you care about
* **[Dogana](https://github.com/kingpinzero/Dogana)**: a tiny Windows app that checks a downloaded file before you open it, with VirusTotal and the No-Intro and Redump catalogues

## License
TOTO's code follows the framework license, PolyForm Noncommercial 1.0.0.
Rally de Africa and Rally de Europe are © Prism Arts. This project is not
affiliated with Prism Arts or Sony Interactive Entertainment.
