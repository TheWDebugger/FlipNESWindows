# FlipNESWindows (FlipNES v2.0)

A native Windows port of **FlipNES v1.95** (the single-file HTML/JavaScript NES emulator). It is not a wrapper around the web page: the
emulation core was translated to C++17 and the front end is a plain Win32 application (menu bar, status bar, standard dialogs, tool
windows) in the style of Mesen / FCEUX / Nestopia. No runtime dependencies; the MinGW build is a single static `.exe`.

## Building

You need a Windows toolchain. Pick one:

* **MSYS2 (simplest)** – in the *MSYS2 MINGW64* shell: `pacman -S --needed make mingw-w64-x86_64-gcc`, then `make` in this folder. Result: `build/FlipNES.exe`.
* **Visual Studio 2019/2022 or Build Tools** – open an *x64 Native Tools Command Prompt*, then `build_windows.bat`
  (or `cmake -S . -B build -A x64 && cmake --build build --config Release --target FlipNES`). Result: `build\Release\FlipNES.exe`.
* **MinGW-w64 on Windows** – `build_windows.bat` from a prompt with `g++` and `cmake` on the PATH.
* **MinGW-w64 cross-compiler on Linux/macOS** – `./build_mingw.sh` (needs `x86_64-w64-mingw32-g++` and `-windres`). Result: `build/FlipNES.exe`.
* **No toolchain** – push this folder to GitHub; `.github/workflows/build.yml` builds `FlipNES.exe` and uploads it as an artifact.

Run `FlipNES.exe`, drop a `.nes`, `.fds` or `.zip` on the window (or File > Open). Settings, states, battery saves, cheats and captures live in
`%APPDATA%\FlipNES` (create an empty `portable.txt` next to the exe to keep everything beside it instead).

## What is ported

| Area | Status |
|---|---|
| CPU (all official + unofficial opcodes, bus-cycle accurate, interrupt polling, DMA/DMC conflicts), PPU (dot-accurate, sprite evaluation quirks, open bus), APU (all channels, DMC, frame counter) | ported 1:1 |
| Mappers 0, 1 (MMC1), 2, 3, 4 (MMC3), 5 (MMC5 with ExRAM/split/PCM/pulses), 63, 90 (J.Y. Company) | ported |
| Famicom Disk System: drive model, disk audio, side swapping, FlipNES boot logo patch, save disk image | ported (needs your own `disksys.rom`) |
| EPSM (YMF288: FM, SSG, rhythm) expansion audio, auto-detect | ported |
| NTSC/PAL, bitcrush, MIDI view of the APU (to a Windows MIDI device), pulse sweep toggle | ported |
| Cheats: Game Genie and hex codes, per-game list | ported (Tools > Cheats) |
| TAS playback: FM2/FM3, BizHawk BK2, R08, input offset, power-on RAM patterns | ported (Tools > Movie) |
| Display filters: Flipnote (dithered / solid / 3D) with all its settings, CRT scanlines, aperture grille, CRT composite, NTSC bleed, LCD grid, Game Boy, Virtual Boy, greyscale, sepia, soft | ported |
| 15 palettes incl. FCEUX generator (tint/hue), load / save `.pal` | ported |
| Overscan, aspect ratios, integer scaling, GIF recording, screenshots, "bypass screen limits" (no sprite limit, left 8 px) | ported (GIF/PNG written natively) |
| Memory viewer / ROM hex editor (CPU, RAM, PRG, CHR, PPU, OAM, palette, find, go to, Save ROM), PPU viewer (nametables with scroll window, pattern tables, palettes) | new native versions |

Added for a desktop app: save-state slots 1-10 plus state files, battery-backed `.sav` files, recent games, `.zip` loading, drag & drop,
XInput gamepads (first = player 1, second = player 2) with a rebinding window, full screen, pause when inactive, fast-forward (hold Tab) and speed menu.

**Not ported** (these exist only in the browser version): the built-in Web-Audio MIDI synths, the capture-card filter, the tile editor, the
"extended view / full map" bypass screens, the per-colour palette editor, touch controls. (The hex and PPU viewers cover most of the editor's use.)

## Accuracy checks (done on Linux, against the original JavaScript)

The core builds without any Windows code. `tests/compare.py` generates ROMs for every supported mapper (a register fuzzer that pokes PPU/APU/mapper
registers from an LFSR, and random-opcode ROMs that jump to random addresses with random registers), runs the **original JavaScript** headless in
Node and the C++ core on each, and compares CPU registers, cycle counter, PPU registers, a hash of every frame, RAM/VRAM/OAM and the
**audio samples**. Result: identical on all of them (audio max difference 0.0), including PAL, soft/hard reset, EPSM, bitcrush and bypass
options. Also: ASan/UBSan clean, save-state round trip bit-exact on every mapper, bitcrush/movie/cheat/FDS smoke tests (`tests/extras.cpp`).

    g++ -std=c++17 -O2 -w tests/headless.cpp src/nes_core.cpp -o /tmp/headless
    python3 tests/compare.py fuzz nrom,mmc1,mmc3,mmc5,jy,ntdec 1,2,3 120     # needs node + numpy

Not verified against the original: FDS and movie playback (no BIOS or movie files were available to compare), and the Windows front end
itself, which could not be compiled in the environment this was written in (no Windows toolchain). It was syntax-checked against stubs and the
build workflow is provided; if the compiler reports an error, it will be a small front-end one and the core is unaffected.

## Layout

    src/nes.h, nes_core.cpp, core_*.inl, data_gen.inc   portable emulation core (data_gen.inc is generated from the original by tools/gen_data.py)
    src/win/                                              Win32 front end: main, tools (hex/PPU/cheats/video dialogs), video, audio (waveOut), input (keyboard + XInput), util (zip/PNG/GIF/ini)
    ref/flipnes.js, ref/run_ref.js                        the original script and its headless runner (test oracle)
    tools/mkrom.py                                        6502 assembler + test ROM generator
    tests/                                                comparison, save-state, extras tests

## Default keys

Pad 1: arrows, Z = B, X = A, Shift = Select, Enter = Start. Pad 2: W/A/S/D, F = B, G = A, R = Select, T = Start.
Ctrl+O open, Ctrl+R reset, Ctrl+Shift+R power cycle, Pause pause, F5/F7 quick save/load, Tab fast-forward, F11 full screen, F12 screenshot, F9 GIF,
Ctrl+K cheats, Ctrl+H memory viewer, Ctrl+T PPU viewer, Ctrl+E tile editor (copy/paste tiles with Ctrl+C / Ctrl+V), Ctrl+D switch FDS disk side.
