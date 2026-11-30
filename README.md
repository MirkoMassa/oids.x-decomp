# OIDS.X native port

A from-scratch C reimplementation of **OIDS.X 10.0.4** (Xavagus Prime Software,
2003, PowerPC Mac OS X), rebuilt from a decompilation of the original
executable. One code base (C99 + SDL2 + OpenGL) builds for:

* **macOS** (Apple silicon and Intel) — `oids.app`
* **Windows** (64-bit) — `oids.exe` + `SDL2.dll`
* **Web browsers** (WebAssembly + WebGL) — `oids.html` / `.js` / `.wasm`, deployed to
  <https://mirkomassa.github.io/oids.x-decomp/> on every push to `main`

The port contains **no original game data**. At start-up it reads graphics,
sounds, the 1990 artwork file, lookup tables and galaxies from your own copy
of OIDS.X (the folder holding `OIDS.X.app` and `Galaxies`).

## What is in

Everything you see while playing the original: the V-Wing flight model,
terrain and pixel-exact collisions, all ground bases and their AI, all nine
Biocrete spacecraft, OIDs and jails, the mothership (drop-off, pick-up,
docking, refuelling, unloading), NovaBombs, photons, shields and recharging,
exhaust smoke, starfield and nebulae, the status display and messages in the
original font, scoring and bonus ships, lives and game over, planetoid
completion with the warp cockpit screen, a Galaxy Chooser, Preferences
(rebindable keys, display options) and gamepad support.

Differences from the original, by design or necessity:

| | |
|---|---|
| Registration | Played under the **unregistered** rules, exactly as the original enforces them (3 ships, one bonus ship, no high-score entry, no ending planetoid, launch notice). Unlock codes were tied to the original Mac's network hardware and Xavagus' server no longer exists, so code entry is not ported — and it is not bypassed. |
| Not ported | Galaxy/planetoid **editor**, the QuickTime intro movie, the registered-only ending (OIDROMIDA), posting high scores to xavagus.com. |
| Menus | The Carbon windows (Galaxy Chooser, Preferences, About) are recreated as in-game screens with the original font and artwork. |
| Collision timing | Checked once per 83 ms game tick (the original also re-checked on interpolated in-between frames). |

## Controls (defaults — change them under Preferences)

| Action | Key | Gamepad |
|---|---|---|
| Rotate counterclockwise / clockwise | ← / → | left stick, d-pad |
| Thrust | Left Shift | A, right trigger |
| Fire | Left Ctrl | B |
| Fire NovaBomb (hold, release to detonate) | ↑ | X |
| Shields on | ↓ | Y, left trigger |
| Recharge shield | Space | right shoulder |
| Pause / resume | Esc (Return resumes) | Start |
| Quit to Galaxy Chooser (while paused) | Q | |
| Sound on/off | M | |

## Building

### macOS

```bash
brew install cmake sdl2
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Put `build/oids.app` inside (or next to) your OIDS.X folder and double-click
it, or run `build/oids.app/Contents/MacOS/oids /path/to/OIDS.X`.

### Windows

Visual Studio 2022 + vcpkg:

```bat
vcpkg install sdl2:x64-windows
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

or cross-compile from macOS/Linux with MinGW-w64 and the official
`SDL2-devel-<ver>-mingw` package:

```bash
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake \
      -DSDL2_DIR=<SDL2-devel-mingw>/x86_64-w64-mingw32/lib/cmake/SDL2 -DCMAKE_BUILD_TYPE=Release
cmake --build build-win -j
```

Copy your OIDS.X folder to the PC (the `.app` is just a folder) and put
`oids.exe` + `SDL2.dll` inside it, or run `oids.exe C:\path\to\OIDS.X`.

### Browser

```bash
brew install emscripten          # or install emsdk
emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web -j
```

Serve `build-web/` over HTTP (e.g. `python3 -m http.server -d build-web`) and
open `oids.html`. The page asks the player to choose their OIDS.X folder; the
files stay in the browser tab. For your own private use you can instead
package your files into the build with `-DOIDS_PRELOAD=/path/to/OIDS.X` —
don't publish such a build, it contains the original game data.

`.github/workflows/build.yml` builds macOS, Windows (MSVC and MinGW) and the
web version on every push.

## Testing hooks

`OIDS_SCREENSHOT=out.bmp OIDS_TICKS=N` runs N logic ticks as fast as possible,
saves a frame, prints the game state and exits (never opens audio).
`OIDS_SCRIPT=".150 T10 R4 F6 B1"` feeds input (T thrust, L/R rotate, F fire,
B NovaBomb, S shield, `.` idle; number = ticks). `OIDS_START="g,p"` jumps to
galaxy g (Galaxy Chooser order), planetoid p. `OIDS_SHIP="x,y,dir"`,
`OIDS_OPEN_JAILS=1`, `OIDS_NO_JAILS=1`, `OIDS_CARRY=n` set up scenarios.
`OIDS_SCREEN=chooser|about|prefs|warp` renders a front-end screen.
`OIDS_MUTE=1` silences a normal run.

## Reverse engineering

`re/NOTES.md` documents the original: its code encryption (and how
`re/tools/decrypt*.py` undo it), every file format, and the routines each
source file reproduces — every function in `src/` names the original routine
(`FUN_xxxxxxxx`) it ports. `re/decomp/` (git-ignored) holds the Ghidra
decompilation; regenerate it with `re/tools` — never publish it.
