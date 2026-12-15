<div align="center">

# The Oracles Project

**Play Oracle of Ages and Oracle of Seasons in widescreen, on Windows, macOS, Linux and Android.**

Your own ROM, untouched · Item hotkeys · Languages · RetroAchievements · Lua mods · Fan games

[![Latest release](https://img.shields.io/github/v/release/thibautbus/top)](https://github.com/thibautbus/top/releases) [![Downloads](https://img.shields.io/github/downloads/thibautbus/top/total)](https://github.com/thibautbus/top/releases) [![All Contributors](https://img.shields.io/badge/all_contributors-4-orange.svg)](#contributors-)

**[Download](https://github.com/thibautbus/top/releases/latest)** · [Getting started](#getting-started) · [FAQ](#faq) · [Fan games](docs/PLAYING.md#fan-games) · [Manual](docs/PLAYING.md) · [Report a problem](https://github.com/thibautbus/top/issues/new/choose) · [Building](docs/BUILDING.md)

![The Oracles Project: play Oracle of Ages and Oracle of Seasons in widescreen, with your own ROM. An illustration of the original screen, and the rooms around it that the Enhanced view shows, between the cool side of Ages and the warm side of Seasons](docs/assets/banner.png)

</div>

## How this build differs from upstream

This branch builds on [The Oracles Project v1.6.0](https://github.com/thibautbus/top/releases/tag/v1.6.0).
The upstream launcher handles Turbo, the floating HUD, focus pausing and save folders.
The [source comparison](https://github.com/omegamalkior/top/compare/c87c9399...oracles-modified)
shows the additions. The [build notes](BUILDING-MODIFIED.md) include the history of the 1.5 port.

**Starting and closing**

1. **Skip the launcher** starts the selected game immediately when its ROM is ready (`skip_launcher=on`, the default). Quit game returns to the home screen.
2. That game loads its savestate before its first frame (`load_state_at_launch=on`, the default). Holding **C** at launch skips that for once, with a notice.
3. **F8** writes the savestate, then closes the game and the launcher. On a controller, **RB (R1) held, then L3 + R3** do the same; the sticks pressed then are the combo's, not their hotkeys'. A savestate that cannot be written keeps the game open.
4. On Windows, point both shortcuts at the same executable. Put **Ages** or **Seasons** (also **OoA** or **OoS**) in each shortcut name as a separate word, in any letter case. A name with both games or neither opens the chooser. Direct launches use the executable name when Windows supplies no shortcut. With Skip the launcher off, the named game is highlighted.
5. On Windows the launcher is a windowed app with no console window, and still writes to a terminal it was started from. Steam launches skip legacy DirectInput scans to avoid startup stalls. XInput and SDL's HID drivers remain available. For a DirectInput-only controller, launch outside Steam or set `SDL_JOYSTICK_DIRECTINPUT=1` for the game.
6. The launcher's window always opens in borderless fullscreen. **`** (the key under Esc) toggles fullscreen too, as F11 does, on the home screen and in a game.
7. Portable mode: a `user-data` folder one level above the executable's folder, when present, is used instead of the executable's own, so the Seasons and Ages folders side by side share one `settings.txt`.

**Screen and picture**

8. **UltraWide**, a fifth Window choice: fullscreen with Enhanced in a 21:9 picture (Near 344x144, Medium and Far 480x200), at the largest whole scale (`ultrawide=on|off`). A dungeon's large room keeps the normal framing, centred. Savestates load across Fullscreen and UltraWide, and choosing either from the pause menu carries the running game over to it.
9. Window is chosen for the screen's shape: a 16:9 desktop gets Fullscreen, a 21:9 one UltraWide, also after a savestate load. A running game is carried over to the new surface without touching the player's savestate.
10. **New Link sprite**: the "newlink" BPS graphics patch (Link redrawn, sprite data only) is applied in memory when the patch files sit beside the launcher or the ROM. The ROM stays the original for profiles, mods, languages and savestates. `graphics_patch=on`, the default.
11. UltraWide keeps floating panels near the center of the picture. Inventory, map and save pages retain the wide gameplay camera.
12. The native Panels settings control placement and size. Binding any of controller slots 5–8 expands the grid to ten tiles with room for all eight shortcuts and the two item buttons.
13. A floating B or A tile shows the item an item button lent it, not the slot's own. The underline for a pending request is gone because it only flickered.

**Smooth camera and Enhanced view fixes**

14. The sword swung while walking stays with Link instead of flickering a fraction of a pixel off his hand.
15. A thrown boomerang is no longer taken as something Link holds, which made it tremble and made Link flick back a pixel near its turn.
16. A lag frame (an item hotkey on a moving platform) keeps the wide world instead of flashing the framed core with its status bar. It is also placed where the game drew it, so the whole room no longer jumps a pixel sideways for a frame, with a thin strip at its edge, when an item hotkey (the feather) is used while the camera follows Link in a dungeon's large room.
17. Ricky, Dimitri or Moosh stopped on the line between two rooms is drawn whole, not cut along the line. Waiting past a room's line, he no longer shifts a pixel each time Link takes a step. In a large room, what stands past the game's screen (a companion waiting there) no longer sits a pixel off the ground while the screen scrolls with Link.
18. The sword or a rod swung across a room's right or bottom line, which has no sprite entry there, is drawn instead of missing.
19. The rooms of the lake below Sunken City (Seasons) are drawn with their own tiles. Shown beside the house's island, the trees there could take that island's tiles: their lower halves turned to dark arches. The view waited one frame too few for the tiles those rooms load after the scroll.
20. Link no longer shows a short after-image as he walks off a room's edge into the next one (with the Gambatte core). On the frames the room loads, his half past the window's edge was drawn a pixel or more ahead of the half inside it, so for a few frames he looked doubled.

**Controls**

21. The home screen and pause menu also hide an idle pointer.
22. **More options › Focus loss behavior** defaults to **Freeze and auto-resume**. Switching windows stops gameplay and audio until you return. **Open pause menu** waits for manual resume. **Continue playing** keeps the game running in the background. Changes apply when you resume.
23. **L3** alone opens the pause menu when released. **R3** uses native Turbo when assigned to it. An unassigned R3 toggles Enhanced. Either can be bound to an item hotkey in Controls instead (upstream's Controls gave up waiting when the menu's button, L3, was pressed; an item hotkey's cell now takes it, and Guide cancels there): R3 then stops toggling Enhanced, and L3 leaves opening the menu to Guide. With B button combos on, **B + R3** toggles Enhanced and **B + L3** opens the pause menu, whatever the sticks are bound to.
24. **Turbo** on **F10** (a toggle), or **B + RB** with B button combos on (below; the triggers did it before): the game at 2.5 times its speed, two frames in five heard. On a display of 150 Hz or more every frame is shown, one game frame apart, instead of two in five.
25. **Rewind** on **F9** (a toggle), or **B + LB** with B button combos on: the last 108000 frames (half an hour) are kept, a frame's difference from the next a few hundred bytes (about 1 MB a minute, at most 1 GB). Holding the pair goes back three states per frame shown, plays each frame's sound backwards, and keeps the wide Enhanced view (`rewind=on`, the default). With B held, LB and RB are the pair's and do not fire their item hotkeys; B is let go in the game as the pair starts, so the sword is not held through it. LB or RB alone are still item hotkeys. On the keyboard, **F9** toggles rewind and **F10** toggles fast forward: the other key switches, the same key stops. **B button combos** (Settings › More options, `b_combos=on|off`, **off by default**) turns all the B + button shortcuts on: B + LB rewind, B + RB fast forward, B + R3 view, B + L3 menu.
26. Item hotkeys: pressing the button while its item is still lent gives the item back at once. The quiet time before the automatic return is 4 frames, not 30, and A is tried first as the carrier so the sword on B is left alone.
27. The triggers can be item hotkeys too: in Controls, an item hotkey's controller cell takes **LT** or **RT** as it takes LB or RB (`pad_hotkeyN=lefttrigger|righttrigger`). That trigger is then the hotkey's, and its floating tile reads LT or RT. A trigger the menu had moves to the hotkey, Guide alone opening the menu then; the game's own buttons still take no trigger. **Eight item hotkeys on a controller**: four more slots, 5 to 8, each with its own item per game (`hotkey_seasons_5` to `_8`). They have no button until `settings.txt` names one: `pad_hotkey5=lefttrigger`, `pad_hotkey6=righttrigger`, `pad_hotkey7=leftstick`, `pad_hotkey8=rightstick` give LT, RT, L3 and R3 an item each, taken in the inventory like the first four and shown in their cells of the floating tiles. Controls lists the first four slots only and never takes a button of the others; L3 held by a slot leaves the pause menu to Guide and Escape (or B + L3 with B button combos on).

**Notices, menus and settings**

28. "State saved" and "State loaded" notices appear for F5/F7 and the pause menu, even without RetroAchievements.
29. Those notices and the reminder stand two lines from the top, centred between the floating panels, moving down only when a panel is in the way. Before, they sat over Link on a 3440x1440 screen.
30. RetroAchievements notifications appear at the bottom right and stay inside the 16:9 scene on a 21:9 screen. **More options › Startup banner** shows your RetroAchievements progress when a game starts. It defaults to Off. Unlocks, completion notices and warnings still appear.
31. **Settings › More options** in the launcher: general preferences and separate HUD and Gambatte submenus. Scroll one row at a time with the mouse wheel, arrow keys or D-pad. Changes are saved immediately.

    The four Floating HUD switches start off and apply as soon as you resume play.

    - **Large hearts** keeps hearts at game size when the other panels use half scale.
    - **Item/Rupees Swap** puts items at the top right and rupees at the bottom left. It overrides the bottom corner choice where there is space and touch controls are absent.
    - **Compact grid** tightens keyboard spacing and shows ten controller cells even with only four hotkeys assigned. Eight assigned controller hotkeys already use this grid.
    - **Inset panels** keeps Near panels within a centered 240-pixel area at 16:9, matching UltraWide.

32. The pause menu has a **More options** item above Quit to launcher. It highlights **HUD**. Open it for the four Floating switches, HUD style, panel color, button layout, opacity, panel size and item corner. These share the settings in Display and apply when you resume. More options' "Graphics patch" row is named "New Link sprite".

**Emulation and sound**

33. **Gambatte**, a third core besides SameBoy and mGBA: libgambatte from gambatte-core commit 5a41a68, with hooks, frame ends and a savestate for the launcher (`core=gambatte`, `--core gambatte`). Open **More options → Gambatte** in the launcher or pause menu for colour correction, front light, dark filter, opposing directions, GBA hardware, interframe blending and resampler. Routes and savestates record the core (a Gambatte savestate loads only on Gambatte); the harness takes `--core gambatte` and `--gba`, `tools/check_routes.py` knows it, `config/gambatte.json` pins the commit, and the credits name it. `Gambatte-COPYING.txt` and `Gambatte-NOTICE.txt` ship beside the exe: a build with Gambatte is GPL-2.0 as a whole; the rest of the source stays MIT.
34. Gambatte's sound can go through RetroArch's Sinc resampler (`gambatte_resampler=sinc`), 45 to 51 dB clean instead of 21 to 27 dB, and its level is brought down to SameBoy's (it was 5.4 dB louder).
35. `sound_delay=20..70` sets how many milliseconds of sound are kept queued (70 by default, as before).
36. The audio rate control follows the queue over 16 frames instead of one, which removes a 20 Hz pitch wobble on every note.

**Tests and tools**

37. The tests link `cursor_idle.c`, the SDL backend makes no calls without a window (`--no-window`), and the harness compares the floating hearts at the scale they are drawn. Tests were added for R3, the notices beside the panels, the achievement toast's corner and turbo's pacing.
38. `docs/PLAYING.md` and `docs/REFERENCE.md` describe the toasts' new corner, `sound_delay` and the More options rows; `.gitattributes` exempts `third_party/gambatte` from whitespace checks.
39. The historical testing notes in BUILDING-MODIFIED.md describe earlier versions.

## What it is

The Oracles Project runs your own ROM of Oracle of Ages or Oracle of Seasons, untouched, in a Game Boy Color emulator core, and adds what the original screen could not show: a widescreen view with the rooms around Link, options that make the game easier to play and to read, languages, mods and four fan games, Oracles Combined among them. Nothing of the game's code is rewritten, so it plays as it always did; [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) says how.

- **Widescreen**: Enhanced shows the rooms around Link in the shape of your screen, at three distances, Near, Medium and Far; Faithful keeps the original picture, 160x144, exactly what the game draws.
- **Easier to play**: item hotkeys (four keys that use or equip an item without the menu), swimming with a button held rather than tapped, continuous transitions (Link keeps walking as the screen scrolls), a turbo that plays twice or four times as fast, and cheats if you want them (no damage, ammo and rupees that never run out).
- **Easier to read**: a compact text whose letters take their own width, a wider text box, a larger text for small screens, and instant text.
- **[Filters](docs/PLAYING.md#display--picture)**: Scanlines, CRT, LCD (the grid of a Game Boy screen), Smooth, xBR, HQ2x or OmniScale over the game's picture, with a preview as you choose.
- **[Languages](docs/PLAYING.md#languages)**: French, German, Italian, Spanish and the European English, taken from your own European ROM; Japanese, from your own Japanese ROM; Polish, Kaxus's fan translation, from your Polish ROM or its patch; Brazilian Portuguese, Kl3b1nh0's fan translation, from your Brazilian Portuguese ROM or its patch; simplified and traditional Chinese, the fan translation by 啪嗒啪嗒, 小笨笨 and 怕淋, from your Chinese ROM or its patch on your Japanese ROM; and Korean, the fan translation by Herrero and team, from your Korean ROM or its patch.
- **[RetroAchievements](docs/PLAYING.md#retroachievements)**, if you want them: log in with your account for achievements on Ages and Seasons' original ROMs, in casual mode, savestates included.
- **Saves**: import a save from another emulator or from the European game; on a computer, keep every save in one folder of your choice; on Android, export a copy to play it elsewhere.
- **[Portable mode](docs/PLAYING.md#portable-mode)**: on Windows, and on Linux with the `.tar.gz`, the settings and mods stay in the game folder, to play from a USB stick or keep several copies side by side.
- **Lua mods**: houses, characters who talk and minigames, which act on the game through the game's own routines and replay exactly.
- **Fan games** from their BPS patch, applied in memory to your ROM: Gifts of Kinomi and Moonrise Regalia on Oracle of Ages, Temple of Seasons on Oracle of Seasons, and Oracles Combined, both Oracles in one, on their two European ROMs.
- **Two emulator cores**: [SameBoy](https://sameboy.github.io/), the accurate reference, or [mGBA](https://mgba.io/)'s Game Boy core, lighter, for small devices.

![The launcher's home screen: Oracle of Ages chosen, with its menu (Start game, Cartridge, Controls, Display, Mods, Cheats, Exit), and Oracle of Seasons and the fan games beside it](docs/assets/launcher-home.png)

## Featured in

- [icrewplay.com - Oracle of Ages e Seasons in widescreen](https://www.icrewplay.com/zelda-oracle-ages-seasons-widescreen-fan/) (Italian)
  > *"It's an interesting contrast with projects that rebuild a game entirely from scratch. Here, creativity is not just about adding new graphics, but about cleverly using the information that already exists in the old game. The result shows how much room there still is to experiment with retrogaming, even when a title seems known in every detail."* (translated from Italian)
- [reddit.com - What is the best way to play every game of the series in 2026?](https://www.reddit.com/r/legendofzelda/comments/1xvtjn2/what_is_the_best_way_to_play_every_zelda_game_in)
  > *"An incredible port of both games with a seamless overworld map with no screen transitions and instant text boxes to smooth out the gameplay. Item hotkeys are also a thing so you can assign items to specific keys/buttons making item switching way less tedious. These improvements are really a game changer for these games as no remake or even a remaster exists for them yet."*
- [gamingworld.uk - Two widescreen ports of the Oracle games](https://gamingworld.uk/news/two-widescreen-ports-of-zeldas-oracle-games-arrive-one-rebuilt-in-c-and-one-built-around-an-emulator)

The project is also listed on:

- [decompbuddy.com](https://decompbuddy.com/games/the-legend-of-zelda-oracle-of-ages-game-boy-color-thibautbus)
- [pcport.org](https://pcport.org/en/game/the-legend-of-zelda-oracle-of-ages-oracle-of-seasons-pc-port)
- [quiverlauncher.com](https://quiverlauncher.com/apps/the-legend-of-zelda-oracle-of-seasons-oracle-of-ages-the-oracles-project)
  > *"Beautiful in-app menus allow for both base games to be played, as well as multiple [fan games] and mod management. The full screen world is a really nice touch and works great during movement. Its everything I could have wanted as a 7yo kid."* (a player's report)
- [recomplauncher.com](https://recomplauncher.com/game/top)
  > *"Excellent project! You've breathed new life into two classic games [of the series] that deserve way more recognition. I highly recommend them to all [its] fans!"* (a player's report)
- [sourceforge.net](https://sourceforge.net/projects/the-oracles-project.mirror/)
- [thegamingemporium.com](https://thegamingemporium.com/game/the-legend-of-zelda-oracle-of-ages-and-oracle-of-seasons-pc-ports/)

## Download

The [latest release](https://github.com/thibautbus/top/releases/latest) has a file for each system, ready to play with your own ROM; its notes say more about each file.

| System | File | First launch |
| --- | --- | --- |
| Windows, 64-bit | `…-windows.zip` | Unzip the folder and run `the-oracles-project.exe`. It is not signed: if SmartScreen warns, choose **More info**, then **Run anyway**. |
| macOS 11 or later, Apple Silicon and Intel | `…-macos.zip` | Unzip it and move The Oracles Project to Applications. It is not notarized. On macOS 11 to 14, right-click it the first time and choose **Open**. On macOS 15 or later, open it once, then choose **Open Anyway** in **System Settings › Privacy & Security**. |
| Linux x86_64 | `…-linux-x86_64.AppImage`, `.tar.gz` | Make it executable (`chmod +x`, or in the file's properties) and run it. If it does not start, take the `.tar.gz`, extract it and run `./the-oracles-project`. |
| Linux ARM64 (Raspberry Pi 5, Asahi Linux...) | `…-linux-arm64.AppImage`, `.tar.gz` | As on x86_64. Experimental, not yet tried on real hardware; feedback welcome. |
| Android 10 or later | `…-android.apk` | Open it to install it, allowing your browser or file manager to do so when Android asks. |

## What you need

Your own ROM of Oracle of Ages or Oracle of Seasons, from the US cartridge, which the port recognizes by its SHA-1. Everything else is optional: the European and Japanese ROMs for their languages, a fan translation's patch for its language (on the US ROM, or the Japanese ROM for Chinese), and a fan game's patch, from its authors, as they distribute it. A `.zip` holding the ROM or the patch works too; 7z and RAR archives do not. Any other ROM of an Oracle plays in Faithful only.

| Cartridge ROM | Expected SHA-1 |
|---|---|
| Oracle of Ages (US) | `880374fb978b18af4aa529e2e32f7ffb4d7dd2f4` |
| Oracle of Seasons (US) | `ba1268290fb2b1b70505d2d7b5825fc8a4816a4b` |
| Oracle of Ages (EU), for its languages | `9f2dff3c46406839f839a8d535353dfc1e3e8670` |
| Oracle of Seasons (EU), for its languages | `360b9408e569ba826212eac1ebea1b09573cb48c` |
| Oracle of Ages (JP), for Japanese | `596aa066ccee9fae71643576f7526baa22d26d6d` |
| Oracle of Seasons (JP), for Japanese | `08bf49d7e225c695f64d38131cb720decb84b663` |

| Language patch, or the ROM it makes | Expected SHA-1 |
|---|---|
| Brazilian Portuguese 1.0, by Kl3b1nh0 (`.ips`, E4T), on Ages (US) | `59885133e38300f7c287c633947376095713b8b3` |
| Brazilian Portuguese 1.0, by Kl3b1nh0 (`.ips`, E4T), on Seasons (US) | `588e386a0ec6ebbdd568c0b46d7912a15f1b3cf6` |
| Chinese (Simplified), by 啪嗒啪嗒, 小笨笨 and 怕淋 (`.bps`), on Ages (JP) | `0f04323abf61f991686f23b35a6bf46b3f7bff62` |
| Chinese (Simplified), by 啪嗒啪嗒, 小笨笨 and 怕淋 (`.bps`), on Seasons (JP) | `282ed2d0299fa02d86bffc8e24f564aafe64cf1e` |
| Chinese (Traditional), by 啪嗒啪嗒, 小笨笨 and 怕淋 (`.bps`), on Ages (JP) | `be7d62439771c785ed4729203082d4bb62ccf861` |
| Chinese (Traditional), by 啪嗒啪嗒, 小笨笨 and 怕淋 (`.bps`), on Seasons (JP) | `d2e0ac6c0183bfa27027165f6a6ff770c7b8b3ad` |
| Korean 1.02, by Herrero and team (`.ips`), on Ages (US) | `b00087bffe22c772a8eee0bf76cc5d226fba0a23` |
| Korean 1.00, by Herrero and team (`.ips`), on Seasons (US) | `7787669c0fcb59e0fc739e13961fcc7dd925600a` |
| Polish 1.0, by Kaxus (`.bps`), on Ages (US) | `5173a7aa608597ae7d5ac054d610914d0a292c0d` |
| Polish 1.0, by Kaxus (`.bps`), on Seasons (US) | `b8cac23dd9e7129eafb66cffebd06e718f81213d` |

| Fan game patch | Expected SHA-1 |
|---|---|
| Gifts of Kinomi 1.1.2 (`.bps`), on Ages (US) | `bb0837fd2c62a8b3ea05da22ed6049ab57cfa1e2` |
| Moonrise Regalia 1.0.6 (`.bps`), on Ages (US) | `fcef50de31ce3e57d3e23cd846c0749e42098e08` |
| Oracles Combined 1.6 (`.bps`, one per language), on both Ages (EU) and Seasons (EU) | in [Oracles Combined](docs/PLAYING.md#oracles-combined) |
| Temple of Seasons 1.073 (`.bps`), on Seasons (US) | `0646e0a8fd6830198e453fdfeeea4a0a7c01cdf4` |

## Getting started

1. **Install** the file for your system (above), and open The Oracles Project. The home screen lists Oracle of Ages, Oracle of Seasons and Fan games: the arrows or the d-pad choose, Enter or A opens, Escape or B goes back, and the mouse and touch work too.
2. **Choose a game**, then **Cartridge** in its menu.
3. **Choose ROM…** and pick your ROM (a fan game asks for its patch too); on a computer, dropping the file on the window does the same. The page says whether the port recognizes it.
4. **Play**, at the bottom of the page, or **Start game** in the game's menu. The game starts in Enhanced, the widescreen view; **Display** changes the view, the window and the quality.

![The Cartridge page: the ROM recognized, the save beside it, the optional European ROM and the language](docs/assets/launcher-cartridge.png)

In the game, the arrows move Link, X is A, Z is B, Enter is Start and Backspace is Select; Escape, or L3 on a controller, opens the pause menu. Your save is written beside your ROM, under its name (`Oracle of Ages.sav` for `Oracle of Ages.gbc`), in the format other emulators use. The [manual](docs/PLAYING.md) has every page, key and setting.

## FAQ

**Which ROM do I need?** Your own dump of the US cartridge of Oracle of Ages or Oracle of Seasons, which the port checks by its SHA-1 ([What you need](#what-you-need)); a `.zip` holding it works too, 7z and RAR do not. A language other than English (US) needs its edition besides the US ROM: the European ROM for English (EU), French, German, Italian and Spanish, the Japanese ROM for Japanese, Kaxus's Polish ROM or patch for Polish, Kl3b1nh0's Brazilian Portuguese ROM or patch for Brazilian Portuguese, the Chinese ROM, or its patch with the Japanese ROM, for simplified or traditional Chinese, Herrero and team's Korean ROM or patch for Korean, each chosen in the game's **Cartridge › Editions**. Any other ROM of an Oracle plays in Faithful only.

**Which device can run it?** On a computer, **Display › Quality** starts on Max, the farthest view on the accurate core; on Android, on High or Medium, by the device's processor and memory. On any system, after a game that ran slowly, the home screen suggests a lighter quality. On a Steam Deck, run the Linux AppImage, added to Steam as a non-Steam game so that the Deck's controls reach the port.

**How do I bring my save from another emulator?** Open the game's **Cartridge** page and choose **Import save…**. It takes a `.sav` from another emulator, another device or the European game, keeps the save it replaces in a `Backups` folder beside it, and refuses a file that is not a save of that game. On Android, **Export save…** puts a copy where you choose. [Saves](docs/PLAYING.md#saves) says more.

**Will an update keep my saves and settings?** Yes. Your saves stay beside your ROMs (or in your **Settings › Saves folder**) and your settings in your user folder, so the new version finds both: on Windows, unzip it where you like; on macOS and Linux, put it in place of the old one; on Android, install the new APK over the old one. A portable copy (**Settings › Portable mode**) keeps its settings in the game folder: move `portable.txt`, `user-data` and your ROMs into the new version's folder before deleting the old one ([Portable mode](docs/PLAYING.md#portable-mode)). On Android, 1.1.0 and earlier were a different application, which the new one installs beside and does not read: copy your save from the old application's `files/roms` folder over USB, bring it in with **Import save…**, then uninstall the old application. Each release's notes say whether the savestates (F5) of the version before still load. The home screen says when a newer version is out.

**Where do I get the fan games?** From their authors, as BPS patches. The port needs the exact versions in the table of [What you need](#what-you-need), and applies the patch in memory to your own US ROM (Oracles Combined, to your two European ROMs joined): the game's **Cartridge** page asks for the files. [Fan games](docs/PLAYING.md#fan-games) says more.

**Something went wrong: what should I send?** Open an [issue](https://github.com/thibautbus/top/issues/new/choose) with your system, your device, the version (at the bottom left of the home screen) and the log, and never a ROM. On Windows and macOS, play until the problem shows, choose **Quit to launcher** in the pause menu, which writes the end-of-game report, then attach `the-oracles-project.log`, beside `settings.txt`: in `%APPDATA%\the-oracles-project\` on Windows, `~/Library/Application Support/the-oracles-project/` on macOS. The run before is kept beside it as `the-oracles-project.previous.log`: after a crash and a new launch, that is the one to send. On Linux, start the launcher from a terminal and copy what it prints. On Android, it is `Android/data/org.theoraclesproject/files/the-oracles-project.log`, reachable from a computer over USB.

## Building from source

The port builds with CMake on Linux, macOS, Windows (MSYS2 UCRT64) and Android, and the CI builds and tests all four on every pull request: [`docs/BUILDING.md`](docs/BUILDING.md). This repository holds no ROM, no asset and no code of the games, and the CI checks that no byte of a ROM enters it.

## Documentation

| Document | For |
| --- | --- |
| [`docs/BUILDING.md`](docs/BUILDING.md) | building on each platform, the options, the tests, releasing |
| [`docs/PLAYING.md`](docs/PLAYING.md) | the manual: the launcher's pages, the keys, the saves, the fan games, Android |
| [`docs/REFERENCE.md`](docs/REFERENCE.md) | the command line, every setting of `settings.txt`, the options in detail, the log |
| [`docs/MODDING.md`](docs/MODDING.md) | writing a mod in Lua |
| [`docs/ROUTES.md`](docs/ROUTES.md) | recorded routes, the differential harness, the route suite |
| [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) | the layers, the rules between them, the SameBoy strategy |
| [`docs/GAME_HOOKS.md`](docs/GAME_HOOKS.md) | what the host hooks in the game and where it may write |
| [`docs/ROM_DATA_FORMATS.md`](docs/ROM_DATA_FORMATS.md) | the formats of the ROM's data |
| [`CONTRIBUTING.md`](CONTRIBUTING.md) | the rules of the code and of a change |
| [`docs/README.md`](docs/README.md) | every document, by reader |

## AI-assisted development

This repository was developed with AI assistance. Every change, whoever writes it, is held by the same checks: the tests the CI runs without a ROM, the route suite replayed on the games with its run hashes kept, the text and boundary checks, and a review before it is merged.

## Credits

- [oracles-disasm](https://github.com/Stewmath/oracles-disasm), the disassembly of both games by Stewmath and its contributors: the addresses and symbol names the host reads and hooks are generated from its symbol files.
- [SameBoy](https://sameboy.github.io/) by Lior Halphon and its contributors: the emulator core the game runs in, the accurate one, with one patch to its sound output.
- [mGBA](https://mgba.io/) by Vicki Pfau and its contributors: the lighter core the game can run in, for small devices.
- [Gambatte](https://github.com/sinamas/gambatte) by sinamas and its contributors: libgambatte, the third core this modified build adds (from gambatte-core, GPL-2.0).
- The New Link sprite ("newlink" BPS graphics patch, [romhacking.net hack 8343](https://www.romhacking.net/hacks/8343/)) by Stripes: the redrawn Link this modified build applies.
- [thibautbus/top](https://github.com/thibautbus/top) by thibautbus and its contributors: The Oracles Project itself, which this modified build is based on.
- The fan games the port recognizes, and their authors:
  - Gifts of Kinomi, by ZerotoKoops, Stewmath, Gamma and Ralfaro
  - Moonrise Regalia, by PontiusStone
  - Oracles Combined, by soaresden, continuing Crossworld, by vinheim3
  - Temple of Seasons, by Jay (like the bird, not the letter) and Ralfaro
- The fan translations the port recognizes, and their authors: Polish, of Ages and Seasons, by Kaxus; Brazilian Portuguese, of Ages and Seasons, by Kl3b1nh0 (E4T), revising R_Lopes and Fserve's of Seasons (Tradu-Roms) and Luccasdavid's of Ages (Disco Voador Romhacking); Chinese, simplified and traditional, of Ages and Seasons, by 啪嗒啪嗒, 小笨笨 and 怕淋; Korean, of Ages and Seasons, by 헬레오 (Herrero) and team: 마니놓기, text; 스타킬러, art

## License

The port is under the MIT license ([`LICENSE`](LICENSE)). It vendors or embeds, each under its own license, shipped with the binaries (the full list, with each license's file, is [`docs/THIRD_PARTY.md`](docs/THIRD_PARTY.md)):

- [SameBoy](third_party/sameboy/) (Expat/MIT), the emulator core;
- [mGBA](third_party/mgba/)'s Game Boy core (Mozilla Public License 2.0), with one patch, and the [inih](third_party/mgba/core/src/third-party/inih/) it uses (BSD 3-Clause), the lighter emulator core;
- the picture filters: SameBoy's CRT, LCD, HQ2x and OmniScale shaders (Expat/MIT) and Hyllian's xBR (MIT), in [`launcher/shaders/`](launcher/shaders/);
- [Lua](third_party/lua/) (MIT), the mods' runtime;
- [SDL 3](https://libsdl.org/) (zlib), built from the release pinned in `config/sdl3.json`;
- [stb_truetype](third_party/stb/) (MIT or public domain) and [NanoSVG](third_party/nanosvg/) (zlib), the launcher's text and motifs;
- [rcheevos](third_party/rcheevos/) (MIT), for RetroAchievements;
- the fonts [Marcellus](third_party/fonts/marcellus/), [Alegreya Sans](third_party/fonts/alegreya-sans/), [JetBrains Mono](third_party/fonts/jetbrains-mono/) and a subset of [Noto Sans CJK](third_party/fonts/noto-sans-cjk/) (SIL Open Font License);
- the Gradle wrapper of the Android build (Apache 2.0).

Oracle of Ages and Oracle of Seasons are Nintendo's; this project is not affiliated with Nintendo. The fan games are their authors'.

## Contributors ✨

Thanks go to these wonderful people:

<!-- ALL-CONTRIBUTORS-LIST:START - Do not remove or modify this section -->
<table>
  <tr>
    <td align="center" valign="top" width="14.28%"><a href="https://github.com/thibautbus"><img src="https://avatars.githubusercontent.com/thibautbus?s=100" width="100px;" alt="thibautbus"/><br /><sub><b>thibautbus</b></sub></a><br /><a href="https://github.com/thibautbus/top/commits?author=thibautbus" title="Code">💻</a> <a href="https://github.com/thibautbus/top/commits?author=thibautbus" title="Documentation">📖</a> <a href="https://github.com/thibautbus/top/commits?author=thibautbus" title="Maintenance">🚧</a></td>
    <td align="center" valign="top" width="14.28%"><a href="https://github.com/Theeohn"><img src="https://avatars.githubusercontent.com/Theeohn?s=100" width="100px;" alt="Theeohn"/><br /><sub><b>Theeohn</b></sub></a><br /><a href="#userTesting-Theeohn" title="User Testing">📓</a></td>
    <td align="center" valign="top" width="14.28%"><a href="https://github.com/SiggeMcKvack"><img src="https://avatars.githubusercontent.com/SiggeMcKvack?s=100" width="100px;" alt="SiggeMcKvack"/><br /><sub><b>SiggeMcKvack</b></sub></a><br /><a href="https://github.com/thibautbus/top/commits?author=SiggeMcKvack" title="Code">💻</a></td>
    <td align="center" valign="top" width="14.28%"><a href="https://github.com/gabe565"><img src="https://avatars.githubusercontent.com/gabe565?s=100" width="100px;" alt="gabe565"/><br /><sub><b>gabe565</b></sub></a><br /><a href="https://github.com/gabe565" title="Code">💻</a></td>
  </tr>
</table>

<!-- ALL-CONTRIBUTORS-LIST:END -->
