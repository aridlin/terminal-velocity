# Terminal Velocity — Beneath the Surface

A courier platformer inside an inhabited iceberg. Carry the mail, reconnect the heating network, and meet the people keeping an impossible city running.

**The terminal is the game.** Portraits, scenery and animation use Unicode cells: blocks, Braille, line drawing and lettering. The window edition displays the **same cell framebuffer**, with bundled fonts, when a terminal is inconvenient.

[Polska instrukcja](README.pl.md) · [Classic courses](docs/LEGACY.md) · [Development](DEVELOPMENT.md)

## The journey

Explore the **Lower Harbor**, **Lazarus Heating Works**, **Windowsill Estate**, the **Archive of Silence**, the **Underfrost Gardens**, and **the Crown**: six settlements, 84 authored traversal templates, lessons, machinery, moving barges, a stranded conductor and a fragile delivery. Eight optional character tasks unlock letters, service and tram shortcuts, a rooftop shortcut, a harbor garden, outfits and movement trials. The journey restores the network, opens the beacon above the city, and returns to a playable morning in the harbor.

The complete story follows the original network plan through the cultivation chambers to the fractured Crown. Irrigation unfolds living bridges; exposed maintenance cradles and shutter counterweights lead to the beacon. An ordinary-input automated run with all eight tasks takes about 35 minutes of active simulation plus 15 minutes of estimated reading. This is **not a measured first-player duration**, and the planned 100–140 minute human playtime has not been established.

Transit tokens restore a dash when collected. Twelve open the Mastery Trial, and twenty-four open the Breakwater Survey at the Lower Harbor quay. Tokens count across campaign districts or within a single Endless Expedition.

Afterwards, revisit settlements and authored routes, start endless expeditions, or attempt the six district mastery trials. Each trial combines seven expert rooms with a final movement examination. Time, fewest retries and collection records are independent. Explicit seeds have separate records; mastery unlocks a visible badge and outfit.

Ordinary dialogue appears character by character, with short recorded voices. The Crown film plays with spoken Polish or English dialogue and subtitles. **E / Enter** during typing shows the text immediately and keeps the remaining conversation at that pace; each page still waits for your next press. Long passages paginate on smaller screens. **P** pauses the dialogue.

Desktop editions start in Polish. A fresh browser visit follows the browser language (Polish for Polish preferences, English otherwise); saved games and explicit choices take precedence. Use **PL / EN** beside the browser entrance or **L** in the game to change dialogue, objectives and controls. Observation and exploration are rewarded, but optional discoveries never gate the ordinary story.

## Start playing

Linux, inside a terminal:

```sh
./play.sh
./play.sh --ssh                  # terminal protocol input; no evdev helper
./play.sh --terminal-view        # identical Unicode graphics in an SDL window
./ghostty-play.sh                # open a new Ghostty window
```

The story supports **34×24 cells** or a wide **56×20** layout; **110×34** is recommended. Classic courses require **76×24**. The window can be resized; **F11** toggles fullscreen. **Ctrl +/−** changes cell size and **Ctrl 0** resets it; high-density displays scale automatically. By default, losing focus during play pauses the game. **Enter/P** resumes. You can disable this in Settings.

On Windows 10/11 x64, extract the whole package and run **play.cmd** in Windows Terminal, or **play-window.cmd** for the window edition. Keep `assets/` beside the executables. The window edition needs the included `SDL2.dll`; the terminal executable does not. No administrator access is needed on Windows.

The default Linux input backend reads real evdev key presses and releases. If access is unavailable, `play.sh` uses the existing keyboard helper: it asks for sudo locally, opens the keyboard, permanently drops privileges, and runs the game as you. It changes no groups or device permissions. `--ssh` and the window edition avoid that helper.

SSH: `ssh -t gra@prol.aridlin.pl`. Play as a guest or sign in with your website account to continue its synced save. Press Q in the game to return to the account menu. Each guest visit has independent temporary progress and lasts up to two hours.

## Controls

| Key | Action |
| --- | --- |
| A/D or left/right | Move |
| Space, W or up | Jump. Hold for height or reach toward a ledge after a dash. On a vine, release direction and steer with or against the swing, then jump to launch. |
| X or Shift + direction | Dash |
| S/down | Tap at speed on solid ground to slide. Jump during the slide to carry speed. Fast fall in the air, smash fragile footing or drop through a moving platform. Press Down + Jump on a pressure piston to launch. |
| E/F | Talk, operate machinery, collect a task object |
| B | Detailed illustrated inspection of a nearby object or character; B closes without operating it; reading gauges records their evidence |
| E/Enter | Continue dialogue/inspection text or leave a completed room |
| R | Fast checkpoint retry |
| Tab | Quest book; B switches active/completed/notes, W/S selects, E focuses a task or reads a record |
| J | Journey map; B switches districts/room route, W/S selects a destination or route leg, Enter travels when available |
| P/Escape | Pause or close a panel |
| M | Main menu |
| U | Mute/unmute |
| Q | Save and quit |

The amber body means a dash is ready; blue means it is spent or temporarily restricted by a delivery. The hanging cyan **▥** cells restore a spent dash. An empty casing lights up again after 2.5 seconds. The **◆** tokens are optional. Lamps mark checkpoints. Bright platform edges are collidable; dim architecture is scenery. Red hazards remain dangerous during a dash.

Three techniques extend the original forgiving movement: **dash along the ground, then jump** to keep momentum; **dash upward beside a wall, then jump** to bounce away; **jump from a rising platform** to inherit its lift. Keep holding forward and press Jump as the ground dash ends to carry speed into takeoff. The first 67 ms after the dash still count, with less carry the longer you wait. Lessons have nearby checkpoints, and expert routes combine these techniques.

The menu offers continue/new story, endless expeditions, mastery trials, settings and classic courses. Use **J** on an expedition/trial entry to choose an unlocked district. **Enter** resumes its saved run; **R/N** starts a fresh one. A new story replaces story progress after confirmation, while keeping mastery records, outfits and separate expeditions.

## Seeds, retries and saves

```sh
./play.sh --expedition --seed 73
./play.sh --trial --seed 73 --district 2
./play.sh --campaign --language en
./play.sh --legacy --summit
```

Districts unlock through the journey. A trial unlocks after Kuba's movement task or the end of this opening. Without an explicit seed, a new expedition gets a new layout. With `--seed`, a fresh run repeats that challenge. For compatibility, **`--seed` alone selects the old procedural mode**; include `--campaign`, `--expedition` or `--trial` for the iceberg game.

Death and continue preserve the assembled route. Retry returns to the latest lamp; story and task progress remain. Saves contain campaign, expedition and trial checkpoints separately, with verified atomic replacement and a recovery copy.

- Linux: `$XDG_STATE_HOME/terminal-velocity/progress.dat.iceberg`, normally `~/.local/state/terminal-velocity/progress.dat.iceberg`.
- Windows: `%LOCALAPPDATA%/TerminalVelocity/progress.dat.iceberg`.
- `TV_ICEBERG_FILE` selects a separate iceberg profile. `TV_PROGRESS_FILE` changes the legacy profile path and its default `.iceberg` companion.

Old `progress.dat` records remain intact. Keep both files when backing up. Future save versions are protected from overwrite. Saves at the end of the opening can continue when more districts are authored.

Unreadable files are preserved with an `.unreadable` suffix when a slot is saved again. In the browser, use the download buttons for the affected slot to retrieve the most recent unreadable primary file and backup.

Open **Settings → 6 Saves and debug tour** to switch between three save slots. Slot 1 uses your existing save and is the slot synced with a browser account. The other browser slots are local. On desktop, use `--save-slot 2` or `--save-slot 3` to start in another slot.

**Debug tour** in the same menu lets you play selected room templates and read what changed. Go through the exit to continue to the next sample. While paused, use **↑ / ↓** to change rooms. Press **M** to return to the list. The tour does not write to any save slot.

In the tour picker, press **N** to start the parkour sequence at the harbor crane. Press **R** to restart a room with the moving platforms back at their starting positions. The SDL launcher also accepts `--terminal-view --scene parkour`.

Press **B** at the title screen for six district puzzles. Collect both tokens to open each shutter. Use **R** to reset the room, **P** then **↑ / ↓** to practice another, or **M** to return without changing your campaign. SDL also accepts `--terminal-view --scene puzzles`.

Press **E** on the title screen to escape a rolling blackout. Movement starts the clock. Each token drives the darkness back. The closer the edge gets, the louder the two music layers become. A capture restarts the current district.

In puzzles and blackout runs, press **E** at the lamp to take an optional delivery. Batteries start with four seconds and gain 0.4 seconds per token. Glass locks the dash. Stamp a parcel by catching the vine or cable tow. Collect both tokens and reach the receiver by the gate for a spare airborne dash in the next room.

Press **X** at the title for **Endless Escape**. Each round visits all six districts in shuffled order. Three layouts per district change the landing and token line. You have three lives. Capture, falling, an expired battery or a manual retry costs one. Clear a leg for 100 points and add 50 for a delivery. At the exit, press **Enter** to continue or **E** to race a faster blackout for double points on the next leg. The best score lasts for this play session.

## Sound and SSH

Recorded music, harbor water, heating machinery, material footsteps and character cues share the same engine in both frontends. Settings have separate music/effects/ambience levels and outfit selection. **1/2/3** cycles the volume groups; **4** cycles unlocked outfits.

SSH is quiet by default. `--audio` enables sound on the remote game host, not streaming to your client. `--mute` starts silently. Sources, modifications, licenses and hashes are in [audio credits](assets/audio/CREDITS.txt) and the [manifest](assets/audio/manifest.json).

`--ssh` negotiates kitty keyboard events for simultaneous presses/releases. When unavailable, **basic mode** uses A/D to start running, S to stop, Space to jump and X to dash. **I/O** dashes upward/downward; the current run direction makes a diagonal, so press S first for a vertical dash. Basic jumping uses a fixed hold interval. `--ssh-basic` forces this mode.

## Live ghosts

```sh
./terminal_velocity --relay 27888
./play.sh --expedition --seed 73 --connect HOST:27888 --room friends
```

Use the same game/content version, district, mode and seed. Ghosts appear only on compatible routes, have no collision, and disappear during menus, dialogue or focus loss. Use the updated relay for iceberg routes. Legacy racers remain separate. The relay uses UDP; room names are grouping labels, not passwords. There is no shared story state or recorded replay system.

## Build and verify

Linux needs a C++20 compiler and make. SDL2 and FreeType are needed only for the window. Debian/Ubuntu build packages: `g++ make pkg-config libsdl2-dev libfreetype6-dev`; Arch/CachyOS: `base-devel pkgconf sdl2-compat freetype2`.

```sh
make -j2 all
make test
python tools/test_iceberg_tui.py   # requires Python pyte; real PTY flows
./iceberg_tests 10000 1000 expert
./iceberg_branch_tests 2
```

`make terminal_velocity` builds the terminal without graphical libraries. `make test` covers legacy physics/networking, 10,000 structural seeds, 1,000 simulated routes, story/task progression, all template branches, mastery, compact bilingual dialogue, interrupted saves and SDL smoke checks. These are reproducible checks, not proof about every possible seed or human playtime.

Native Windows terminal build in MSYS2 UCRT64:

```sh
make windows windows-tests MINGW_CXX=g++ MINGW_WINDRES=windres
```

For the native window build, install UCRT64 SDL2/FreeType development packages and use `make terminal_velocity_sdl.exe MINGW_CXX=g++`. On Linux with MinGW-w64, **tools/build_windows_sdl.sh** downloads checksum-pinned official dependencies and builds both executables plus `SDL2.dll`. See [third-party notices](THIRD_PARTY.md).

GitHub CI tests Linux and native Windows terminal/shared logic. Its existing Windows artifact contains the terminal edition; the separately prepared **window edition** also includes the SDL executable and DLL. Windows window testing includes cross-compilation and Wine; physical Windows graphics/input testing remains separate.

The original graphical frontend is retained with `--diagnostic`. The event, mountain chapters and precision summit remain available through **Classic courses**; the [older guide](docs/LEGACY.md) documents those modes.

## Online race and co-op (development)

Choose Multiplayer from the main menu to create or join a private two-courier expedition. Race runs eight rooms with independent progress and finish times. Co-op shares machinery, pickups, fragile-platform state and checkpoints; both couriers must reach each exit. Confirm readiness with Enter/E. Matches use the host's real 120 Hz simulation and compressed 30 Hz Unicode frames, so network latency affects control response. Campaign saves and solo records are isolated.

Both couriers choose the same route in the lobby. Press **Enter** for the classic eight rooms or **X** for six blackout districts. The blackout starts after the countdown. Race clocks and retries are independent. In co-op you share tokens, fragile surfaces and retries. Press **E** once per room to push the blackout away from your partner, even while waiting at the gate. Both couriers must reach the exit. Pause and map are disabled during a blackout match.

The browser has Online race, Online co-op and Join room buttons with room entry inside the canvas, including a touch keypad. Native launch options and hosting instructions: [multiplayer/README.md](multiplayer/README.md). Public availability is verified separately from a successful build.
