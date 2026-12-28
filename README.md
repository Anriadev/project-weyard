<p align="center">
  <img src="docs/images/banner.png" alt="Project Weyard: Golden Sun 1 & 2 in one 3DS app" width="100%">
</p>

<p align="center"><b>English</b> · <a href="README.es.md">Español</a></p>

# Project Weyard

**Project Weyard** is a homebrew app for the New Nintendo 3DS that brings the two Golden Sun games for Game Boy Advance together in one place and turns the bottom screen into a live, touch-driven companion: map, party, Djinn, items, bestiary, treasure tracker and more. It also adds the [Tower of Weyard](#tower-of-weyard), a 200-floor challenge with its own save, party, gear and Psynergies.

It is a modified version of the [mGBA](https://mgba.io) emulator. The panel reads the running game's memory, so everything you see is what is happening in your save right now. When you change something, the app asks the game's own routines to do the work, so stats, classes and Psynergy stay correct.

<p align="center">
  <b>Install it straight from your console</b><br><br>
  <img src="docs/images/qr.png" alt="QR code to install the latest version with FBI" width="230"><br>
  <sub>In FBI, choose <b>Remote Install</b> → <b>Scan QR Code</b>. It always installs the <a href="../../releases/latest">latest version</a>.</sub>
</p>

> [!WARNING]
> **For the New Nintendo 3DS family only.** On the 2DS the games are too slow to play, and the original 3DS has the same hardware. See [Supported consoles](#supported-consoles) before you install.

> [!IMPORTANT]
> **No game is included.** You need your own legally obtained ROMs. This repository contains no ROMs, saves or save states, and links to none. Portraits, icons, maps and names on the bottom screen are read from your ROM while you play.

## Contents

- [What it does](#what-it-does)
- [Controls](#controls)
- [Supported consoles](#supported-consoles)
- [Supported games](#supported-games)
- [Installation](#installation)
- [Building from source](#building-from-source)
- [How it works](#how-it-works)
- [Project status](#project-status)
- [Credits](#credits)
- [License and legal notice](#license-and-legal-notice)

## What it does

In every picture, the game is on top and the touch screen is below.

### One app, two games

<img src="docs/images/start.png" alt="Start screen with both games" width="400">

Pick either game from a single start screen with an original animated cover and stereoscopic 3D. If you have a game in both supported languages on your SD card, you can switch between them here.

### Tower of Weyard

A separate game mode with its own party, its own save and its own hall to walk around: 200 floors of battles, a shop, daily events and a long list of things to collect.

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/tower.png" alt="Tower hall with the next floors on the touch screen"><br><sub>The hall and the floors ahead</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-battle.png" alt="Battle on a tower floor"><br><sub>A fight past floor 400</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-floors.png" alt="Choosing which floors to play"><br><sub>Go back to any stretch</sub></td>
  </tr>
</table>

- **Play it right away.** It does not depend on the stories: you do not need a save in either game, and nothing you do in the tower touches them.
- **200 floors, and more after that.** There is a boss every five floors, with the Fusion Dragon on floor 100 and the Doom Dragon on floor 200. Past them, the tower goes on up to floor 999.
- **Enemies from both games**, scaled to each floor. Some floors have a special rule, such as no Djinn, no Psynergy or faster enemies.
- **All eight characters**, starting at level 5 with basic gear. Pick a reward after each boss.
- **Progress is saved every ten floors.** If you fall, you go on from there.

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/tower-shop.png" alt="Tower shop with a new sword selected"><br><sub>New gear in the shop</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-psynergy.png" alt="New Psynergies on a character page"><br><sub>New Psynergies</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-walker.png" alt="Choosing which of the eight characters walks the hall"><br><sub>Choose who walks the hall</sub></td>
  </tr>
</table>

Made for the tower, on top of what the games already have:

- **154 new items**: weapons of every type, armor, shields, helmets, bracelets and rings, with their own icons. **24 new weapon unleashes** come with them.
- **72 new Psynergies**, nine for each character. They are learned by leveling up, from level 6 to level 89.
- **24 new Djinn**, for a total of 80.
- **Summons to earn**: you start with the four basic ones, and bosses guard the other 25.

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/tower-wheel.png" alt="Daily wheel with its prizes and odds"><br><sub>One free spin every day</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-daily.png" alt="Daily challenge page"><br><sub>A new challenge every day</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-upgrade.png" alt="Upgrading a weapon"><br><sub>Upgrade gear up to +5</sub></td>
  </tr>
</table>

- **Daily wheel**: one free spin a day. The odds are on screen and the prizes change every week.
- **Daily challenge**: one special fight a day, with better pay for each day in a row and a prize every seven.
- **Random events**: a wild Djinni, a wandering boss or a band of thieves may show up after a fight. If you already have the prize, you get shards instead.
- **Shop and upgrades**: fights pay in shards. Use them to buy gear or make what you have stronger.
- **Hard mode**: tougher enemies, double shards and a medal for each boss.

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/tower-journal.png" alt="Tower journal"><br><sub>The tower journal</sub></td>
    <td width="50%" align="center"><img src="docs/images/tower-collection.png" alt="Collection with the progress of each kind"><br><sub>577 pieces to collect</sub></td>
  </tr>
</table>

- **Journal**: a bestiary, the bosses with your best times, 24 feats and a collection that tells you where to get each piece.

You need the ROM of The Lost Age, in English or Spanish. Choose **Tower of Weyard** on the start screen.

### Map

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/map.png" alt="Map of Daila with treasures marked"><br><sub>The area you are in</sub></td>
    <td width="33%" align="center"><img src="docs/images/world.png" alt="World map"><br><sub>The world map</sub></td>
    <td width="33%" align="center"><img src="docs/images/chests.png" alt="List of missing treasures"><br><sub>What you are still missing</sub></td>
  </tr>
</table>

- Shows the area you are in, drawn from the game's own tiles, with your position on it.
- **See world** switches to the world map. Drag to look around and use the zoom button to get closer.
- On the world map, place names appear once you have visited them.
- **Chests** lists the treasures you are still missing in the area. They are marked on the map too.

### Party

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/party.png" alt="Party overview"><br><sub>The whole party</sub></td>
    <td width="33%" align="center"><img src="docs/images/character.png" alt="Character page with stats and Psynergy"><br><sub>Stats, class and Psynergy</sub></td>
    <td width="33%" align="center"><img src="docs/images/battle.png" alt="Battle panel"><br><sub>During a battle</sub></td>
  </tr>
</table>

- HP, PP, level and status of every character at a glance. Tap one to see their stats, class and Psynergy.
- Launch Psynergy from the touch screen, and star your favorites to keep them in a quick bar on the map.
- Heal with items or Psynergy, at the same cost as in the game's own menu.
- Tap the class name to see which classes a character can reach and the Djinn each one needs.
- In battle, the tab shows each enemy with its picture, HP, status and weaknesses, plus the summons you have ready. Tap an enemy for its details.

### Djinn

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/djinn.png" alt="All Djinn by element"><br><sub>Every Djinni by element</sub></td>
    <td width="50%" align="center"><img src="docs/images/djinni.png" alt="Options for one Djinni"><br><sub>Trade it or change its state</sub></td>
  </tr>
</table>

- See who carries each Djinni and whether it is set or on standby.
- Move, trade, set or unset Djinn, with a preview of how class and stats will change.

### Items

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/items.png" alt="Inventory"><br><sub>Inventory</sub></td>
    <td width="50%" align="center"><img src="docs/images/item.png" alt="Options for one item"><br><sub>Give, remove or compare</sub></td>
  </tr>
</table>

- Browse each character's inventory and see what is equipped.
- Give, trade, equip, remove and compare items without opening the game's menu.
- Look up which enemies drop an item, and the odds.

### Guide

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/guide.png" alt="Guide menu"><br><sub>Guide</sub></td>
    <td width="33%" align="center"><img src="docs/images/bestiary-list.png" alt="Bestiary list with a picture of each enemy"><br><sub>Bestiary</sub></td>
    <td width="33%" align="center"><img src="docs/images/bestiary.png" alt="Bestiary entry"><br><sub>Bestiary entry</sub></td>
  </tr>
</table>

- **Bestiary**: the enemies you have defeated, with their battle sprite, stats, resistances, drops and attacks.
- **Chests**: what is left in each place.
- **Missing Djinn**: a short hint on where to find each one.
- **Summons**: the Djinn each one needs.

### Game and pause menu

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/game.png" alt="Game tab"><br><sub>Game tab</sub></td>
    <td width="50%" align="center"><img src="docs/images/pause.png" alt="Pause menu"><br><sub>Pause menu</sub></td>
  </tr>
</table>

- Six quick save slots, each with a picture, plus automatic backups of your saves.
- Fast forward and three screen sizes: original, enlarged and stretched.
- In The Lost Age, transfer a finished Golden Sun save using the game's own routine.
- mGBA's pause menu, restyled to match: save states, screenshots, cheats and settings.
- The interface is available in English and Spanish and follows the language of the ROM.

### HOME Menu banner

<img src="docs/images/home-banner.png" alt="3D banner for the HOME Menu, front and side view" width="640">

An original 3D banner, icon and fanfare for the HOME Menu.

## Controls

| Button | Action |
|---|---|
| D-Pad / Circle Pad | Move |
| A, B, L, R, Start, Select | Same as on the Game Boy Advance |
| X | Pause menu |
| Y | Change the screen size |
| Touch screen | The companion panel |

## Supported consoles

| Console | Status |
|---|---|
| New Nintendo 3DS XL | ✅ Tested: runs smoothly |
| New Nintendo 3DS, New 2DS XL | 🟡 Not tested. Same hardware as the New 3DS XL, so it should run the same |
| Nintendo 2DS | ❌ Tested: it opens, but it lags too much to play, and fast forward lags too |
| Nintendo 3DS, 3DS XL | ❌ Not tested. Same hardware as the 2DS, so it is not recommended |

The older models have a much slower processor and less memory, which is not enough to emulate the game and keep the touch panel running at the same time.

## Supported games

| Game | English (USA, Europe) | Spanish (Spain) |
|---|:---:|:---:|
| Golden Sun | ✅ | ✅ |
| Golden Sun: The Lost Age | ✅ | ✅ |

The panel depends on the exact layout of these versions. Other languages are not supported yet.

## Installation

You need a New Nintendo 3DS, New 3DS XL or New 2DS XL ([why?](#supported-consoles)) with custom firmware such as [Luma3DS](https://github.com/LumaTeam/Luma3DS).

1. In [FBI](https://github.com/Steveice10/FBI), choose **Remote Install** → **Scan QR Code** and scan the code at the top of this page. Your console needs to be connected to the internet.
2. If you prefer to do it by hand, download `ProjectWeyard.cia` from the [Releases](../../releases/latest) page, copy it to your SD card and install it with FBI.
3. Create a folder named `mGBA` at the root of the SD card and copy your own ROMs (`.gba`) into it.
4. If you already have a save, put the `.sav` file next to the ROM with exactly the same name.
5. Open Project Weyard from the HOME Menu and choose a game.

If you prefer the Homebrew Launcher, copy `ProjectWeyard.3dsx` to `/3ds/` instead.

Keep a copy of your saves on your computer. The app makes backups of its own, but this is still a hobby project.

## Building from source

You need [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the 3DS tools, CMake, and Python 3 with [Pillow](https://python-pillow.org).

```bash
git clone https://github.com/Anriadev/project-weyard.git
cd project-weyard
./build.sh
```

On Windows, run it with devkitPro's own shell:

```powershell
C:\devkitPro\msys2\usr\bin\bash.exe -l "C:/path/to/project-weyard/build.sh"
```

This creates `dist/ProjectWeyard.3dsx`. To get the `.cia` as well, put [makerom](https://github.com/3DSGuy/Project_CTR) at `tools/makerom/makerom.exe`.

The artwork, banner model and music are generated by the scripts in `tools/portada`. The results are already in the repository, so you only need to run them (with NumPy and SciPy) if you want to change something.

## How it works

| Path | Contents |
|---|---|
| `mgba/` | mGBA source, based on commit [`568c431e`](https://github.com/mgba-emu/mgba/commit/568c431e0dbd32c1a1ef24230a423d6414178195), with our changes. Its `cinema` test suite is left out. |
| `mgba/src/platform/3ds/gs-*` | The companion panel, start screen, cover and the Tower of Weyard (`gs-tower*`, `gs-gear.c`). |
| `mgba/src/gba/gs-mixer.c` | Speeds up the games' audio mixing. |
| `mgba/perfil/` | Profiling data the compiler uses to make the emulator faster. |
| `tools/portada/` | Icon, banner, music and cover generators. |
| `tools/torre/` | Tower floors, gear, icons, Psynergies and hall scripts. |
| `docs/RAM_MAP.md` | Notes on the memory layout of both games (in Spanish). |

Comments in the panel's code are in Spanish.

## Project status

- Developed for and tested on a **New Nintendo 3DS XL**.
- The 2DS has been tested and is too slow. The original 3DS shares its hardware. See [Supported consoles](#supported-consoles).
- Found a bug? Open an [issue](../../issues) with the game, its language, where you were and what you tapped. Please do not attach ROMs.

## Credits

**Project Weyard** is made by [**Anriadev**](https://github.com/Anriadev), with [Claude Code](https://claude.com/claude-code) as programming assistant.

It would not exist without the work of others:

- **[mGBA](https://github.com/mgba-emu/mgba)** by Vicki Pfau (endrift) and its contributors: the emulator that runs everything here.
- **[devkitPro](https://devkitpro.org)**, libctru and citro3d: the toolchain and libraries for 3DS homebrew.
- **[makerom](https://github.com/3DSGuy/Project_CTR)** by 3DSGuy and contributors: builds the `.cia`.
- **[gstla_emotracker_pack](https://github.com/Karanum/gstla_emotracker_pack)** by Karanum: memory addresses for The Lost Age.
- **[Alchemy](https://github.com/PascalPixel/alchemy)** by PascalPixel: character data layout, and how the game runs battles and scenes.
- **StrategyWiki** and **Golden Sun Syndicate**: references used to check Djinn locations. The hints in the app are written in our own words.
- **[Azahar](https://github.com/azahar-emu/azahar)**: the 3DS emulator used for testing.
- **Camelot Software Planning** and **Nintendo**: creators of Golden Sun.

mGBA includes further third-party libraries; their notices are in [`mgba/README.md`](mgba/README.md) and `mgba/src/third-party`.

## License and legal notice

The code is released under the [Mozilla Public License 2.0](LICENSE), the same license as mGBA. Third-party components keep their own licenses.

This is an unofficial, non-commercial fan project. It is not affiliated with, endorsed by or sponsored by Nintendo or Camelot Software Planning. Golden Sun, Nintendo 3DS and Game Boy Advance are trademarks of their respective owners. Screenshots of the games belong to their owners, are shown only to illustrate how the app works, and are not covered by this repository's license.
