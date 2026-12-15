# The Oracles Project 1.6.0, modified build

This branch integrates upstream tag v1.6.0 at c87c9399. Compare with
`git diff v1.6.0`. Build once on Windows. Give the same executable two shortcuts named Oracle of Ages and Oracle of Seasons. Other platforms retain `-DORACLES_FIRST_GAME=ages` or `-DORACLES_FIRST_GAME=seasons`.

The main Turbo control, Panels menu and focus pause use the 1.6.0 implementations.
Explicit item shortcuts take precedence over the default Turbo binding. The expanded
grid is used for additional controller slots. The optional 2.5× shortcut and rewind
remain available alongside native 2× and 4× Turbo.

## Historical changes from the 1.5.0 series

The notes below record the original implementation and measurements. For current
controls and layout, see README.md.

1. The mouse pointer hides after 2.5 s without mouse activity and returns on movement
   (new files `launcher/cursor_idle.c`, `launcher/cursor_idle.h`; hooks in `launcher/home.c`,
   `launcher/pause.c`, `launcher/sdl_input.c`).
2. The game is held, silent, while its window is without the focus (`engine/host/host.c`,
   `engine/host/oracles_host.h`, `engine/host/backends.h`, `launcher/sdl_input.c`, `launcher/sdl_backend.c`,
   `launcher/sdl_backend_internal.h`, `launcher/session.c`); `pause_on_focus_loss=on|off` in settings.txt
   (`launcher/settings.c`, `launcher/settings.h`).
3. No console on Windows: the launcher is a windowed application (`launcher/CMakeLists.txt`), and still
   writes to a terminal it was started from (`launcher/main.c`).
4. The home screen opens on Oracle of Seasons (`launcher/home.c`), or on Oracle of Ages for a build configured with
   `-DORACLES_FIRST_GAME=ages` (`launcher/CMakeLists.txt`): the two builds differ in nothing else.
5. Display's Window has a fifth choice, UltraWide: fullscreen, with the Enhanced view in a 21:9 picture whatever the
   screen, where Fullscreen keeps the view's 16:9: near 344x144 (ten times a 3440x1440 screen exactly), medium and
   far 480x200 (480 is the widest surface the engine has; eight times 3840x1600).  A screen of another shape shows
   it at its largest whole scale with black around, never stretched.  `ultrawide=on|off` in settings.txt.
   - the sizes: `oracles_enhanced_view_size_21_9` in `engine/enhanced/compositor.h`; the camera's reducer accepts
     their widths (`engine/enhanced/smooth_camera.h`);
   - a dungeon's large room (176 lines) in a wide band with fewer lines (near's, 128) keeps the normal 256x128
     framing, centred (`oracles_enhanced_world_short_band` in `engine/enhanced/camera.c`, `camera.h`, `view.c`,
     `view_state.c`);
   - the launcher: `launcher/ui/ui_page_display.c`, `ui_page_display_layout.c`, `ui_page.c`, `ui_page_layout.h`,
     `ui_page_nav.h`, `ui_home_nav.h`, `launcher/home_choices.c`, `pause.c`, `pause.h`, `session.h`,
     `session_options.c`, `session_pause.c`, `settings.c`, `settings.h`;
   - tests: `tests/test_zoom_out.c` (ultrawide_near_band), `tests/test_far_fitted.c` (ultrawide_view),
     `tests/test_launcher_page.c`, `tests/test_launcher_nav.c`.
   Chosen from the pause menu, Fullscreen and UltraWide change the running game: when the pause ends on a choice
   that is not the surface the game plays on, the game is carried to it as in 6 (`carry_to_chosen_surface` in
   `launcher/session_pause.c`).
   A savestate taken in Fullscreen loads in UltraWide and the other way round: the game's state is loaded whole,
   and the camera's record, which is the other surface's, is left out, the camera framing Link afresh on the
   surface being played (`oracles_enhanced_sizes_same_view` in `engine/enhanced/compositor.h`;
   `oracles_enhanced_view_state_other_width` and `oracles_enhanced_view_load_state_other_width` in
   `engine/enhanced/view_state.c`, `view.h`; `load_state_from` in `launcher/session_state.c`).  Savestates of two
   of the view's own 16:9 sizes (Near and Far, say) are refused as before.
6. Window chosen for the screen (new files `launcher/auto_display.c`, `launcher/auto_display.h`): a 16:9 desktop
   (1920x1080, 2560x1440, 3840x2160) asks for Fullscreen, a 21:9 one (2560x1080, 3440x1440, 3840x1600, 5120x2160) for
   UltraWide, any other shape for nothing.  Two moments look at it:
   - while the launcher or a game runs (twice a second in a game), the screen counts each time its size is first
     seen or changes: Window goes to its choice unless it is on it already.  Between two changes of the screen a
     choice made by hand holds;
   - right after a savestate is loaded in a game (F7, the pause's Load state), every time
     (`oracles_session_fit_screen` in `launcher/session.c`, called by `load_state_from` in `launcher/session_state.c`).
   - on the home screen the choice is changed and stored at once, with a toast (`launcher/home.c`);
   - in a game (`auto_display` in `launcher/session.c`) the surface cannot change while the session runs, so the game
     is carried over: its state as it stands is written to `<save>.state.switch` (never the player's savestate, and
     without the camera's record, which is the old surface's), the choice is stored, the session ends and the home
     screen starts the game again at once, loading that state before its first frame, then removing the file
     (`launcher/session_state.c`, `session_internal.h`, `session.h`, `home_games.c`, `sdl_backend.c`,
     `engine/host/backends.h`).  It is the route the pause's Load state already takes for a savestate of another
     Display.  Not while a route is replayed or recorded, nor for a game started with --rom.

7. The launcher skipped: opened, it starts its game at once (the one its home screen opens on, see 4) when that
   game's ROM is ready, before the home screen is drawn; the home screen comes when the game is left with Quit game.
   `skip_launcher=on|off` in settings.txt, on by default (`launcher/home.c`, `home_games.c`, `settings.c`,
   `settings.h`, `launcher/ui/ui_home_nav.h`).

8. The game the launcher starts by itself (7) loads its savestate at once, before its first frame, as F7 loads it,
   once, when there is one (`auto_load` in `launcher/session.c`; `home.c`, `home_games.c`, `home_games.h`,
   `session.h`, `session_internal.h`).  `load_state_at_launch=on|off` in settings.txt, on by default.
9. F8 in a game writes the savestate as F5 does, then closes the game and the launcher behind it; a savestate that
   cannot be written keeps the game open, the reason shown (`ORACLES_COMMAND_SAVE_STATE_AND_CLOSE` in
   `engine/host/backends.h`, `launcher/sdl_input.c`, `on_command` in `launcher/session.c`).

10. A savestate saved or loaded is said over the game, "State saved" or "State loaded", in the small notice that says
    Window changed (`oracles_session_save_state`, `loaded_notice` in `launcher/session_state.c`).

11. A graphics patch played over an original ROM (new files `engine/rom/graphics_patch.c`, `graphics_patch.h`,
    `tests/test_graphics_patch.c`): the BPS patches of the "newlink" mod (Link redrawn; they change sprite data in
    bank 0x1A only, no code), `zelda-seasons-newlink.bps` and `zelda-ages-newlink.bps`, found in the launcher's
    folder or beside the ROM, are put into the image a session plays, in memory (`read_graphics_patch` and
    `load_game` in `launcher/session.c`).  The ROM is identified before, so it stays the original for every profile,
    option, mod, language and savestate; a savestate taken with the patch loads without it and the other way
    round.  Not for a fan game, nor while a route is replayed or recorded.  `graphics_patch=on|off` in settings.txt,
    on by default.  The patches themselves are not part of this tree.

12. On a controller, the right shoulder button (R) held with the left stick pressed in (L3), in either order, opens
    the pause menu as Escape does (`menu_combination` in `launcher/sdl_input.c`).

13. On a controller, both sticks pressed in together (L3 and R3; now RB held, then L3 and R3) do what F8 does: the savestate written, then the
    game and the launcher closed (`close_combination` in `launcher/sdl_input.c`).

    L3 alone opens the menu too, as it is released with no pair made (see the end of this file); so do Guide and
    the menu's button set to another one.
14. Turbo: a controller's right trigger (R2, RT) held (now B with RB, see "Rewind and turbo on B with a shoulder") plays the game faster, now two and a half times (see "Turbo at
    250%, the rewind faster and heard" below; on a display of 150 Hz or more every frame is shown) (`speeds`, `on_rewind` in `engine/host/oracles_host.h`, the loop of
    `engine/host/host.c`; `sb_sdl_speed` in `launcher/sdl_input.c`; `tests/test_host.c`).
15. Rewind: the left trigger (L2, LT) held (now B with LB) plays the game backwards.  A game keeps the state of each of its last
    3600 frames (a minute), only the latest whole and the others as what differs from the one after (new files
    `engine/core/rewind.c`, `rewind.h`, `tests/test_rewind.c`: about 90 KiB plus a few hundred bytes to a few KiB a
    frame); each frame held, the state before is loaded as a savestate of the same session is and the frame played
    from it is shown, without sound (Rewind in `launcher/session_state.c`).  Enhanced stays on the wide world
    meanwhile (see "The rewind three times as fast, in the wide world" below).  `rewind=on|off` in settings.txt, on by
    default.
    A trigger that is the menu's (`menu_pad=lefttrigger` or `righttrigger`) stays the menu's.  Neither in a game
    started with --rom, nor while a route is replayed or recorded.

## Building for Windows

On Windows, as upstream (docs/BUILDING.md): from an MSYS2 UCRT64 shell, `./tools/build_windows.sh`.

Cross-compiled from Linux, as the delivered exe was (llvm-mingw 20261104, CMake, Ninja, SDL 3.4.16 sources):

    cmake -G Ninja -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=mingw.cmake -DCMAKE_BUILD_TYPE=Release -DORACLES_RETROACHIEVEMENTS=ON \
          -DBUILD_TESTING=OFF -DORACLES_SDL3_FROM_SOURCE=ON -DCMAKE_EXE_LINKER_FLAGS=-static
    cmake --build build-win --target oracles

where mingw.cmake sets CMAKE_SYSTEM_NAME to Windows and CMAKE_C_COMPILER / CMAKE_RC_COMPILER to
llvm-mingw's x86_64-w64-mingw32-clang and x86_64-w64-mingw32-windres. The result is
build-win/the-oracles-project.exe and SDL3.dll.

The licences are upstream's: MIT for the project (LICENSE), and those of the bundled parts in third_party/.

## Holding C at launch

With C held on the keyboard as the game starts, the savestate is not loaded by itself (`auto_load_held_back` in
`launcher/session.c`): the game starts from its own save, and a notice says so.

## L3 opens the menu again

L3 alone opens the pause menu again, as it is released (`menu_stick_waits` in `launcher/sdl_input.c`), so that L3 with
R3 can still be made from either stick first.  R with L3 is no longer a pair of its own (item 12 is withdrawn).

## The floating status bar in UltraWide

On a surface wider than 16:9 the floating panels are laid out for the 16:9 picture in its middle and moved there
(`laid_width`, `laid_left` in `engine/enhanced/view_floating.c`), and UltraWide's near view (344 x 144) takes the panels
at half the game's scale as 16:9's near view does (`near_surface`).

## The floating status bar's corners

Without the touch controls the money stands at the bottom-left and the buttons at the top-right
(`engine/enhanced/floating.c`): B and A, or the six tiles, a controller's as LB X Y over RB B A.

## R3, and the floating hearts

R3 alone, as it is released, does what F3 does (`view_stick_waits` in `launcher/sdl_input.c`).  Where the floating
panels stand at half the game's scale, the hearts keep the game's own, twice the other panels' (`hearts_scale`).

## The sword and the smooth camera

With the smooth camera Link is drawn apart from the band, with the objects at his place.  The sword swung as he walks
stands a fraction of a pixel off his place on a frame or two and was left in the band there, under him and off his
hand for that frame; it now goes with him when within a pixel of his place (`engine/enhanced/view_phase.c`).

## Shared settings, and the launcher in fullscreen

In the portable mode a folder `user-data` one level above the executable's folder, when it is there, is used in place
of the executable's own (`oracles_user_dir` in `launcher/portable.c`): the game folders beside each other share one
`settings.txt`.  The launcher's window always opens in borderless fullscreen (`launcher/home.c`).

## Turbo at 250%, the rewind faster and heard

Turbo plays the game at two and a half times its speed (item 14's "twice as fast" was the first version); the
rewind goes back three states in two frames and plays each frame's sound backwards, without the fade in a load
starts (`engine/host/host.c`, `oracles_core_audio_unfaded`).

Of each five frames turbo plays, two are heard.  On a display under 150 Hz only those two are shown and waited for,
the other three played unseen.  The shown frames then stood two and three game frames apart in turn, an uneven step
that read as judder.  On a display of 150 Hz or more (`turbo_every_frame` in `oracles_host_run_config`, set by
`launcher/session.c` from the display's rate) every one of the five is shown, each paced 2/5 of a game frame after
the one before (`pacer_advance_turbo` in `engine/host/host.c`, the remainder carried so the pace stays exact): about
150 pictures a second, every one a step of one game frame.  The present guard that would drop vsync on a late
present is left out for those frames.  `oracles-host` checks both: 100 turbo frames give 100 presents and 40 frames'
sound in 669 to 700 ms of paced time, and 40 presents without host pacing.

## Rewind and turbo on B with a shoulder

Rewind and turbo left the triggers: on a controller, the game's B button held, then LB, rewinds; then RB, turbo; the
rewind wins when both shoulders are held, and the speed ends as either button is let go (`speed_pair`, `sb_sdl_speed`
in `launcher/sdl_input.c`).  The shoulder pressed with B is the pair's, its release too, never its item hotkey's; LB
or RB alone are the hotkeys' as before.  B, pressed first, reaches the game; as the pair starts the game is given its
release, so the sword is not held (nor a spin charged) through a rewind or a turbo, and B's own release then is the
pair's.  After a pause or a wait the pairs start again from B's next press (`sb_sdl_speed_read`): the events name a face button by its label, which the controller's state would not.  "B" is the button `pad_b=` names.
The triggers do nothing in a game unless an item hotkey or the menu has one.  `oracles-launcher-sdl-backend` drives a
virtual gamepad through the pairs (`speed_pairs`).

## L3 and R3 as item hotkeys

Controls already took L3 and R3 for an item hotkey's controller cell, and L3 taken there leaves the menu (Guide
alone), but in a game R3 was always F3's.  R3 an item hotkey has is now the hotkey's (`handle_event` in
`launcher/sdl_input.c`).  `stick_hotkeys` in `oracles-launcher-sdl-backend` checks both.

The menu's own button (L3 at first) gave up a waiting cell in Controls, so it could never be bound there.  An item
hotkey's controller cell now takes it as any other button (`oracles_home_capture` in `launcher/home_input.c`), the
menu left with Guide alone; Guide gives up waiting there, and the hint says so (`device_key` in
`launcher/ui/ui_home_nav.c`).  `oracles-launcher-menu` checks the capture by its events.

Whatever L3 and R3 are bound to, B held then R3 does what F3 does, and B held then L3 opens the pause menu
(`speed_pair`, with the B pairs for rewind and turbo: the stick is the pair's, B let go in the game).

F8's controller combination is now RB (R1) held, then L3 and R3 in either order (`close_trio`): both sticks alone
are free for item hotkeys.  A stick pressed while RB is held, B not, is the trio's, its release too, never its
hotkey's nor the menu's or F3's.  RB itself, pressed first, is still its item hotkey's.

## The controller's tiles on one grid

The floating tiles of a controller stand on the grid L3 LT LB Y X over R3 RT RB B A: each item hotkey's tile in the
cell of the button it is bound to, B and A in theirs (`oracles_floating_pad_cells` in `engine/enhanced/floating.c`,
the slots' buttons handed in as `pad_keys` by `engine/enhanced/view_floating.c`).  All ten cells are shown: a cell no
tile takes is an empty frame with its button's name, faint (`ORACLES_FLOATING_SLOT_EMPTY`), so the panels number
twelve at most (`ORACLES_FLOATING_PANELS`, `ORACLES_ENHANCED_FLOATING_PANELS`, `ORACLES_HOST_SUBPIXEL_PANELS`,
`ORACLES_PAUSE_PANELS`).  With the first buttons, X Y LB RB, the tiles are LB Y X over RB B A (Y and X swapped from
before), L3 LT over R3 RT empty at their left.  A slot on a button off the grid (Back, Start) or on
one another slot has takes its first button's cell, else the first one free.  The sticks' tiles read L3 and R3, not LS
and RS (`engine/session/hotbar_model.c`).  `oracles-hud-floating` checks the default, the empty cells, and the
fallbacks.

## B button combos, off by default

The B combos (B held, then LB rewind, RB turbo, R3 F3's, L3 the menu) are a setting, `b_combos=on|off`, off by
default: Settings › More options' "B button combos", the seventeenth option, right after Rewind, used by the next
game started (`ORACLES_OPTION_B_COMBOS`; `b_combos` in `oracles_sdl_options`, read by `speed_pair` in
`launcher/sdl_input.c`).  Off, B and the buttons pressed with it are each their own: LB and RB their item hotkeys,
R3 F3's, L3 the menu's.  F9 and F10 rewind and turbo either way.  `b_combos_off` in `oracles-launcher-sdl-backend`
checks the default; the More options tests count seventeen.

## F9, F10 and the ` key

On the keyboard F9 toggles the rewind and F10 turbo: the other key's press switches to it, the same key's stops it
(`key_speed`, `sb_sdl_speed` in `launcher/sdl_input.c`); the B pairs win while held.  ` (the key under Escape)
toggles fullscreen as F11 does, in a game and on the home screen (`launcher/home.c`).  F9, F10 and ` join the keys
Controls never binds (`fixed_keys` in `launcher/ui/ui_controls_nav.c`); the Controls page's list of shortcuts is
unchanged.  `speed_pairs` in `oracles-launcher-sdl-backend` checks F9 and F10.

## The triggers as item hotkeys

An item hotkey's controller cell in Controls takes a trigger, LT or RT, as Menu's does (`oracles_home_capture` in
`launcher/home_input.c`, `oracles_controls_capture_button` in `launcher/ui/ui_controls_nav.c`); a game button's cell
still takes none, and a trigger the menu had is left to the hotkey, Guide alone opening the menu then.
`pad_hotkeyN=lefttrigger|righttrigger` in settings.txt.  In a game the trigger is the slot's (`hotkey_trigger`,
`hotkey_trigger_moved` in `launcher/sdl_input.c`): pressed past half its travel and let go under a quarter, as the
menu's trigger; one let go while the game waited is let go when
it goes on (`sb_sdl_speed_read`).  The floating tile names it LT or RT (`engine/session/hotbar_model.c`).
`oracles-launcher-controls` checks the capture.

## A notice stays at the top beside the panels

With the bar floating, a notice over the game (State saved, State loaded, the reminder) stands two lines from the top,
in the middle.  It went under any top panel reaching between 30% and 70% of the width: on a 3440x1440 screen, ten
pixels a line, the item buttons start at 68% and every notice stood 27 lines down, over Link.  The session now gives
the pause the top panels as the screen shows them (`OraclesPauseFrame.panel`, `launcher/session.c`) and `draw_toast`
(`launcher/pause.c`) lays the box out at the top, moving it under a panel only when the box itself would come within
two lines of it.  `oracles-launcher-menu` checks both at 3440x1440.  The overlay is also kept once the reminder and
the launch's notice are gone: without RetroAchievements it was dropped then, and F5's and F7's notices never showed.

## A thrown boomerang is not Link's

The smooth camera draws Link and what he holds apart, at his fraction of a pixel; an object counted as held when its
fraction was his.  A boomerang in flight passes through his fraction every eighth frame: taken then, it trembled, and
far from him the layer was too large and Link went back to his whole pixels for a frame, a flicker backwards near the
boomerang's turn.  `ev_subpixel_layer` (`engine/enhanced/view_phase.c`) now takes an object at his fraction only
when it stood as far from him the frame before (`sub_slot_dx`, `sub_slot_dy`): what the game places from his place,
not what flies past it.

## A lag frame keeps the wide world

An item hotkey (the Feather's, on a moving platform of a side-view room) can make the game take a frame more for its
logic: that frame is drawn again with the scroll registers of the frame before while the camera has moved a pixel, and
the off-camera rule framed it, a flash of the framed core with its status bar.  `framed_area` in
`engine/enhanced/view_mode.c` now keeps in the band a frame drawn with the registers of the last agreeing frame (kept in the rewind's record too), three
frames in a row at most and eight pixels from the camera at most; a cutscene's pan, which writes other registers,
is framed as before.

## More options in the pause menu

The pause menu has a More options item above Quit to launcher: the home screen's page, opened on New Link sprite,
Escape or B back to the pause (`ORACLES_HOME_ITEM_MORE` in `launcher/ui/ui_home_nav.c`, the page's Back in
`launcher/ui/ui_page_options.c`, its clicks and wheel in `launcher/pause.c`).  A change is written to `settings.txt`
at once (`store` in `launcher/home_games.c`) and used by the next game started.  The item is left out of the narrow
menu.

## The notices at the top, the Link sprite's option named

With the status bar floating, the reminder and the notices over a game ("State saved") are drawn two lines from the
picture's top, in the middle, between the panels at the corners; only a panel their box would meet pushes them under
it (see "A notice stays at the top beside the panels").  Before, they went under the lowest panel of the top half.  More options' "Graphics patch" row is named "New Link sprite", Off the game's own Link
(`launcher/ui/ui_page_options.c`; the setting is still `graphics_patch=`).

## The rewind three times as fast, in the wide world

The rewind goes back three states each frame held (`ORACLES_HOST_REWIND_STATES` in `engine/host/oracles_host.h`): the
host asks for the three at once, and the session steps the history back three times and loads the last state alone
(`oracles_session_rewind` in `launcher/session_state.c`), so the cost is one load a frame as before.  Each shown frame's
sound is still played backwards.

Enhanced no longer turns to the framed game while it rewinds.  Each rewind load goes through
`oracles_enhanced_view_rewind_state` (`engine/enhanced/view_state.c`), which is the state load except that the rooms
drawn around and the coarse list are kept: the per-room reads and the coarse list judge them against the game loaded,
as after any frame played (`ev_invalidate_by_reads`), so a room the rewind changed is drawn again and the others stay.
Before, every load threw the whole cache away and the band was black around the room until the player let go.
The rewind's states also carry the view's rewind record in the state's scroll field (`build_state` with `quiet`,
`oracles_enhanced_view_save_rewind_record`): the observer whole and the shakes' history, as they stood when the state
was kept, which the rewind's load puts back.  A state load otherwise rebuilds the observer from the guest, and what it
knew from the frames before is lost for a frame or more: the camera the frame on screen was drawn with (a large room
whose camera moves read as "drawn off its camera"), Link's last real place (parked or warping: a fall, a cutscene's
entry), the scroll under way, the last frames' shake.  With a load every frame the view framed the game in each of
those.  The record is the structure as it is, of this process, and is never written to a file; a savestate's own
scroll record is unchanged.

## B pressed while an item button's item is still on it

An item button lends its item to B (or A) and gives the button's own item back after a quiet spell.  The player's own
press of that button meanwhile now makes the return at once, and is kept from the game until it is made
(`hold_for_return` in `engine/gameplay/item_hotkeys_policy.c`): the shield's button let go, then B, swings the sword.
The quiet spell before a lent button gets its own item back is 4 frames (`ORACLES_HOTKEY_RETURN_QUIET`), not 30.
The launcher has the item buttons try A first as the carrier (`oracles_item_hotkeys_prefer_carrier`): the sword on B
is left alone, and A's own item is the one lent and given back.

## The floating panels inside a dungeon's room, standing still

In the near view the floating panels are laid out in a fixed width the size of a dungeon's room, 240 in the middle
of the surface, the full height (`laid_width` in `engine/enhanced/view_floating.c`): inside the rooms narrower than
the picture, and never moving.

## The B and A tiles while an item button lends its item

While B or A holds an item button's item for a moment, its floating tile shows the button's own item, not the slot's
again (`oracles_item_hotkeys_lent`, `lent_own` in `OraclesEnhancedHotbar`).
A floating tile draws no line under its item for a request waiting: the item buttons act within a frame, and the line
only flickered.

## A third core: Gambatte

Display's Core has a third choice, Gambatte: libgambatte from gambatte-core
(https://github.com/pokemon-speedrunning/gambatte-core, commit 5a41a68), the fork the Pokémon speedrunning community
maintains, accurate and lighter than SameBoy.  `core=gambatte` in settings.txt, `--core gambatte` on the command line.

- `third_party/gambatte`: the library, with its changes for the launcher (`VERSION.md`; `gambatte.patch` is their
  exact difference from that commit): hooks at every read, write and executed opcode, frames ended as SameBoy ends
  them, its memory areas and a savestate for the launcher.  `third_party/CMakeLists.txt` builds it (C++11);
  `config/gambatte.json` records the commit.
- `engine/core/core_gambatte.cpp`: the core (`ORACLES_CORE_GAMBATTE` in `engine/core/core.h`, dispatched by
  `core.c`); routes record it (`engine/session/route.c`), and its savestates load only on it
  (`engine/session/state_refusal.c`, `launcher/session_state.c`).  The harness takes `--core gambatte` and `--gba`;
  `tools/check_routes.py` knows the core.
- RetroArch's Gambatte options that mean something here, in settings.txt (`launcher/settings.c`, applied in
  `launcher/session.c`):
  - `gambatte_colour=launcher|accurate|fast`: with colour correction on, the launcher's own correction, RetroArch's
    "GBC" accurate one (Pokefan531's) or its fast one;
  - `gambatte_frontlight=central|above|below`, for accurate;
  - `gambatte_dark_filter=0..50`;
  - `gambatte_opposing=off|on`: RetroArch's "Allow Opposing Directions";
  - `gambatte_hardware=gbc|gba`: a Game Boy Advance, as RetroArch's GBA emulation (routes record it);
  - `gambatte_blend=off|mix|ghosting|ghosting_fast`: RetroArch's Interframe Blending;
  - `gambatte_resampler=box|sinc`: RetroArch's Audio Resampler, its Sinc (below).
  The others do not apply: the palettes and colorization of the original Game Boy (the Oracles are GBC games), the
  link cable, rumble, turbo buttons (the launcher has its own turbo), the Cosine resampler (GPL version 3, which
  Gambatte's version 2 does not take), Super Game Boy, and the boot loader (always the free CGB boot ROM the other cores use).
- The launcher: `launcher/ui/ui_page_display.c`, `ui_page_display_layout.c`, `ui_page.c`, `ui_page_layout.h`,
  `ui_page_nav.h`, `ui_home_nav.h`, `ui_page_cheats.c` (the credits), `launcher/main.c`.
- `Gambatte-COPYING.txt` and `Gambatte-NOTICE.txt` go beside the executable (`launcher/CMakeLists.txt`).  Gambatte is
  GPL-2.0: a build with it, as distributed, is under the GPL version 2 as a whole; the rest of the source stays MIT.
- Tests: `OraclesCoreOptions` gained its `gambatte` member, which the tests' initializers name.

## Gambatte's sound: RetroArch's Sinc resampler, and its level

- `gambatte_resampler=sinc` (`engine/core/core_gambatte.cpp`, `take_audio_sinc`): Gambatte's 2097152 Hz output goes
  through blipper (`third_party/gambatte/blipper`, Hans-Kristian Arntzen's, MIT, as gambatte-libretro has it: 32
  taps, 64 phases, cutoff 0.85, Kaiser 6.5), which gives 32768 Hz band-limited.  RetroArch's frontend resamples that
  to the device's rate; here a windowed sinc does (24 taps, Kaiser 9, 512 tabled places interpolated), at the rate
  the host's rate control asks each frame.  `box`, the default, is the mean of the source samples each output
  sample covers, as before.
- Measured, a square wave at 1046, 3136 and 6272 Hz: what is not the note or its harmonics lies 21 to 27 dB under
  them with `box` (the grit heard on high notes) and 45 to 51 dB under with `sinc`; the windowed sinc adds nothing
  to blipper's own figure.  `sinc` keeps nothing above 14 kHz.
- Gambatte's mixing was 5.4 dB louder than SameBoy's (1.864 times, the Oracles' music over 30 s).  Both resamplers
  now bring it to SameBoy's level, as the mGBA adapter does for mGBA's.

## The sound's delay

- `sound_delay=20..70` in `settings.txt` (`launcher/settings.c`, not in Display): the milliseconds of sound the host's
  rate control keeps queued at the device (`audio_target_ms` in `oracles_host_run_config`, `engine/host/host.c`),
  70 by default as before.  The device still starts from its prebuffer of 50 ms: started from less, its first pulls
  found the queue empty (a gap at frame 10 on WASAPI); the rate control then brings the queue down within two seconds.
- Measured on Windows (WASAPI, a 175 Hz display, Gambatte, Enhanced): the queue averaged 59 ms at 70 and 34 ms at
  40, without a gap on an idle machine; at 30 and under, gaps.  A machine busy enough to hold the loop for 50 ms or
  more lets gaps be heard at any value, 70 included.
- The picture has no such delay to take away there: the host reads the keys, runs the frame and presents it within
  about 1.6 ms, the frames paced before the keys are read.  What remains is the game's own frame between a key and
  its picture.  RetroArch's Run-Ahead is not ported: it loads a state every frame, and a load makes the Enhanced
  view forget the rooms it drew and resets the guest's text, transition and mod state.
- The rate control follows the queue's level over 16 frames (`AUDIO_RATE_SMOOTH_FRAMES`, `engine/host/host.c`), not
  what one frame reads.  The device takes 20 ms every three frames on WASAPI, so the queue read each frame goes up
  and down by that whatever the rates, and the control made each frame's sound at another pitch: a sawtooth 20 times
  a second, 0.34 % from one frame to the next at a delay of 40 (0.19 % at 70), on every note.  Measured on the real
  device with the output zeroed, 30 s in a room of Seasons: steps of 0.235 % rms before, 0.009 % after; the queue's
  mean and spread the same (40 ms, 3 ms), no gap at 70, 40 or 20, and the queue down from the prebuffer as fast.

## Known differences and checks out of date

- Gambatte, `render.verdict` on some faithful routes: on about 0.3% of frames (Link walking in under the status bar in
  the intro, for one) the launcher's own picture of the frame, which the check compares with the core's, places the
  sprites a few pixels from where Gambatte drew them: the objects it reads are of a slightly different moment than
  the frame Gambatte drew.  SameBoy passes the same frames.  Gambatte's own picture is right; the Enhanced view may
  show a sprite a few pixels off for such a frame.  Not fixed: it lies in when the core's frame events fall.
- `enhanced.floating_blurb_frames`: the floating panels' new places (the rupees bottom left, the hotkeys top right)
  change how many frames the era's blurb stands in a panel's place, so those exact counts in `routes/*/checks.tsv`
  no longer hold, nor the run hashes pinned with them.  The blurb is never hidden (`floating_blurb_hidden=0` on every
  row).  Pinning the new counts needs every affected route run again on SameBoy and mGBA.
- `oracles-launcher-sdl-backend` counts the gamepads open; with a real controller plugged in it counts that one too
  and fails.  It passes with the system's controller drivers turned off (`SDL_JOYSTICK_XINPUT=0` and the like).

## Every setting in the launcher: Settings › More options

The settings this fork added (the Gambatte core's options, the sound's delay) and the ones upstream keeps in
`settings.txt` alone (skipping the launcher, loading the savestate at launch, pausing in the background, rewind, the
view's shape, the camera's profile, the graphics patch, Link in phase) can all be changed in the launcher: the home
screen's Settings button, then More options. The list scrolls one row at a time. Up and down move through it, left and
right change the highlighted one, and each change is written to `settings.txt` at once. The code is
`launcher/ui/ui_page_options.c` (the options and their keys), `oracles_ui_layout_options` in
`launcher/ui/ui_page_cheats.c` (the layout, the launcher's own list page), and `oracles_home_inspect_options` /
`oracles_home_store_options` in `launcher/home_choices.c` (to and from the settings).

## The companion whole at a room's edge

With the continuous transitions Link can stop on the line between two rooms. Riding Ricky, Dimitri or Moosh there,
the animal was drawn cut along the line: his sprites are a block of several, and the wide view drew past the game's
160x128 window only Link's own. `engine/enhanced/view_overlay.c` now builds the companion's sprites from his fields
(`companion_build`), draws under the status bar's rows those of his entries that stand there (his head above a
room's top line, `companion_entry`), and draws the ones the game does not write at all, past the screen's bottom or
right edge (`companion_outside`), into Link's sub-pixel layer when he is ridden.
- What Link holds out is drawn the same way (the weapon item, the items' object 6: the sword, a rod): swung across a
  room's right or bottom line, where portals and doors stand, the blade has no OAM entry (x $a8 or more) and was
  not shown at all.  Its fields are a frame ahead of the OAM on screen and a swing changes pose every few frames, so
  the sprites drawn are those built the frame before, at their place in the world; taken from the same frame, the
  blade showed twice for a frame.  Checked on a savestate in Subrosia, Link on a room's right line swinging right:
  no blade before, the whole swing after.  Not checked: the bottom and left lines, a rod, the spin.
- A companion waiting whole past the window (none of his sprites in the OAM) was placed as Link's built sprites
  are, Link's step of the frame taken off: he moved a pixel against the ground on every frame Link moved.  The step
  is now taken off only what stands at Link's place (`with_link`: the companion ridden, the weapon).  Checked on a
  savestate in Seasons, Dimitri waiting on a room's right line and Link walking in the room beside: his picture
  changed on the frames Link stepped before, and is the same on every frame after.
- In a large room the objects past the game's window are drawn from the drawing kept whose wOam is the OAM on
  screen (`ev_overlay_large_objects`).  Link walking as the camera follows him keeps his place on the screen, so two
  drawings in a row wrote the same OAM under two cameras, and the latest was taken: for as long as the scroll lasted,
  what stood past the window was a pixel off the ground.  Of a companion waiting there the two sprites nearest the
  window were drawn over at the right place by `companion_outside`, the two further ones (x 192 and over) were not:
  his halves a pixel apart.  The drawing taken is now the one placed by the window's camera, the latest that matches
  the OAM only when none was.  Checked on a savestate in Seasons at the 344x144 view, Dimitri waiting right of the
  window and Link walking up as the room scrolls: his two right sprites a line low on most frames of the scroll
  before, all four at one place against the ground on every frame after.  No test covers it; not checked: a
  horizontal scroll, a screen shake, other objects than the companion.

## Achievements' toasts at the bottom right

- RetroAchievements' toasts (an unlock, the game's start, offline, a cheat or a mod) show at the bottom right of the
  game's image, 24 in from its right and bottom edges in the scene's units (20 in 4:3), no longer at its top left
  under the status bar, where they covered the room and the reminder pushed them down
  (`oracles_ui_layout_achievement_toast`, `launcher/ui/ui_achievements_layout.c`; `draw_achievement_toast`,
  `launcher/pause.c`).  `oracles-launcher-menu` draws one over a frame and checks it lies in that corner.
- The toasts are drawn in the scene (16:9, or 4:3), which the drawing clips to: on a 21:9 screen UltraWide's picture
  spans the whole width, the scene only its middle, and the picture's corner lay past the scene's edge, the toast cut
  there.  The corner is kept inside the scene and the output, the toast then at the scene's bottom right.  Checked at
  2752x1152 with a 344x144 picture on Fill, the screen this was reported on.

## Eight item hotkey slots

`ORACLES_HOTKEY_SLOTS` (`engine/gameplay/item_hotkeys.h`), `ORACLES_SDL_HOTKEY_SLOTS` (`engine/host/backends.h`) and
`ORACLES_ENHANCED_HOTBAR_SLOTS` (`engine/enhanced/view.h`) are 8, not 4.  The slots 5 to 8 are a controller's: no key
and no button by default (`oracles_settings_defaults`), read from `pad_hotkey5` to `pad_hotkey8` (and `key_hotkey5` to
`8`) and `hotkey_<game>_5` to `_8`, which `settings.txt` writes only once they hold something, so a file of upstream's
is written back unchanged.  The policy, the backend's commands (`ORACLES_COMMAND_HOTKEY + slot * 8`) and the session
take a slot by its number and needed no other change; nothing of the policy is in a savestate.

Controls still lists four slots (`ORACLES_HOME_SLOTS`).  The others' buttons are handed to it as `extra_pads`
(`oracles_home_inspect_controls`): no cell takes one (`oracles_controls_capture_button`), the menu's button gives way
to one (`oracles_controls_menu_free`, so `oracles_home_resolve_menu_pad` leaves the menu to Guide), and Reset to
defaults keeps them.

The hotbar in the band's gutters draws the first four (`ORACLES_HOTBAR_SLOTS`); the views are worked out for all eight
(`ORACLES_HOTBAR_VIEWS`, `ev_hotbar_views`).  The floating tiles show a slot of 5 to 8 in its button's cell of the
grid when that cell is free (`ORACLES_FLOATING_SLOT_EXTRA`, `oracles_floating_pad_cells`), in place of the empty frame.

Checked by `oracles-item-hotkeys-policy` (the eighth slot lends and returns), `oracles-hotkey-lines`,
`oracles-launcher-settings` (the lines, the menu's button, Controls), `oracles-hud-floating` (the cells) and
`eight_hotkeys` in `oracles-launcher-sdl-backend` (LT, RT, L3, R3 each its slot's command, no pause, no view toggle).
Not checked by a test: the inventory's assignment to a slot of 5 to 8 with a ROM (the same code as the first four's).

The tiles are smaller and closer: `ORACLES_FLOATING_TILE_W` 32 (a pixel right of the picture, not the pad's two),
`ORACLES_FLOATING_TILE_H` 18 (a pixel above and under the picture's 16) and `ORACLES_FLOATING_TILE_GAP` 2, from 33, 20
and 4 (`engine/enhanced/floating.h`); `oracles-hud-floating` has their places.

## The lake's trees in their own tiles

A tileset whose unique graphics carry bit 7 (`wTilesetUniqueGfx`, Seasons' set `$8a`: the lake below Sunken City) has
them loaded once the scroll has ended, not before it: the transfer is queued for the vblank after the frame the
transition ends on.  The ghost took its capture on that frame, so a neighbour run from a room of another set kept that
set's tiles: from the house's island (`$0b`, room 0:5e), the trees of 0:5f, 0:5d and 0:6e drawn with the island's
tiles, their lower halves dark arches.  From a room of the lake's own set the tiles are the same, so it only showed
when the room was run from the island, or chained from it.

The capture now waits, besides the frame after the transition, for the vblank function queue to be empty
(`hVBlankFunctionQueueTail` zero, `vblank_transfer_queued` in `engine/ghost/ghost.c`), for 8 frames at most
(`SETTLE_TRANSFER_WAIT`), so that a queue the game keeps filling never holds a capture back.  Checked by replaying the
player's savestate with Link warped to 0:5e and the band's cache reset: 0:5f now settles a frame later, its tile
`$168` of bank 1 the lake's (`87 ff c7 ff`), not the island's (`ff 39 d7 d7`).  No test covers it: the suite's ghost
tests run synthetic code, not the lake's rooms.

## A half hour of rewind

Rewind kept the last minute (3600 states).  It now keeps the last half hour, `REWIND_STATES` 108000 in
`launcher/session_state.c`, with its byte bound raised to 1 GB (`REWIND_BYTES`).  The history stores each state as its
XOR difference from the next, a few hundred bytes for a frame of walking, so a half hour is typically some tens of MB;
past the byte bound the oldest states are let go, as before.  The Options page and the settings' comments say "half
hour".

## Link's after-image at a room's edge

Walking off a room's edge outdoors, Link showed doubled for a few frames: the half of him inside the game's window a
pixel or more behind the half past its edge.  Seen from the player's savestate, walking right off the bridge east of the
tower (0:6f): on the scroll's first frames, which the game does not finish (`wVBlankChecker` not `$ff`, no copy of
wOam), the transaction moves his sprites itself, in the core's OAM as well (`guest_transaction.c`).  Gambatte's PPU
draws its sprites from the copy its sprite mapper keeps of the OAM, which only writes through the bus update: a write
in place went unseen, and the LCD kept drawing him where the last finished frame left him, for three frames, while the
edge overlay drew the half past the window from the OAM as written, a pixel further each frame.  The sub-pixel camera's
layer could not hide it either: the window's pixels left of the move were unexplained, and the layer was refused on
those frames.

The core now has `oracles_core_oam_written`, which the transaction calls after writing the OAM in place: Gambatte's
`GB::oraclesOamChanged` tells the sprite mapper (`LCD::oamChange` at the vblank's cycle), as a write through the bus
does.  mGBA's renderer and SameBoy read the OAM itself as they draw, and need nothing.  Checked on the replay: his
sprites now step a pixel a frame through the scroll's start, and the sub-pixel layer is refused on no frame (3 before).
No test covers it: the suite's transition tests do not compare the core's picture of him with the OAM.

## A lag frame placed where it was drawn

Jumping with the feather from an item hotkey in a dungeon's large room, while the game's camera followed Link, moved
the whole room a pixel sideways for one frame, a thin strip opening at its edge (seen from the player's savestate and
a capture, both directions).  The hotkey lends the item, whose graphics load on that frame: the game does not finish
its logic in time, and the LCD draws the frame again with the scroll registers of the frame before (SCX 79), while the
observation places the window by the camera that frame was taken for (80).  `framed_area` (`view_mode.c`) already
recognised that as a lag frame and kept the band, but composed it where the camera said, the core's window and the
band's sources a pixel off what the screen showed.

`ev_choose_mode` now moves the observation's window and drawn camera by the registers' difference on a lag frame
(`lag_dx`, `lag_dy`), so the room is composed where it was drawn.  Not in a scroll, whose band is reduced from the
window before the mode is chosen: scrolls are drawn as before.  Checked on the replay with the feather hotkey, walking
right and left: without the change the room stood a pixel aside on the hotkey's frame (twice), with it on none, and
the sub-pixel layer is refused on no frame (2 before).  The B button alone, the feather already on it, loads nothing
and never lagged.  No test covers it: the suite presses no item hotkey in a large room.
