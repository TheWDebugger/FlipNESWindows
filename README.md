# FlipNES for Windows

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
| **More mappers** (generic engine, `src/core_gmap*.inl`, `src/core_gaudio.inl`): see "Supported mappers" below | new, tested with synthetic ROMs only |
| Famicom Disk System: drive model, disk audio, side swapping, FlipNES boot logo patch, save disk image | ported (needs your own `disksys.rom`) |
| EPSM (YMF288: FM, SSG, rhythm) expansion audio, auto-detect | ported |
| NTSC/PAL, bitcrush, MIDI view of the APU (to a Windows MIDI device), pulse sweep toggle | ported |
| **MarioNES MIDI** (Audio > Output > MIDI output device): the sound scheme of MarioNES v1.5 through the Windows default MIDI synth (Microsoft GS Wavetable Synth): square 1/2 = GM program 80 Lead 1 (square), triangle = 74 Recorder, noise = 127 Gunshot, on MIDI channels 0-3, plain note on/off with no pitch bend or volume controller | new |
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

## Supported mappers

Hand-ported from the JavaScript original (checked frame by frame against it): 0, 1, 2, 3, 4, 5, 63, 90 (35/209/211 run on the 90 code, 155 on the MMC1 code, 213 on the 58 code, 151 on the VRC1 code).
`.fds` disks (mapper 20) and the Study Box (186) have their own sections.

Added by the generic mapper engine (PRG/CHR/nametable slot tables rebuilt from each mapper's registers):

| Family | Mappers |
|---|---|
| Discrete logic / simple latches | 7, 11, 13, 30, 31, 34 (BNROM and NINA-001), 38, 66, 70, 71, 72, 77, 78, 79, 86, 87, 89, 92, 93, 94, 96, 97, 107, 113, 133, 140, 144, 145, 146, 148, 152, 177, 180, 184, 185, 232, 240, 241 |
| Multicarts (address latch) | 46, 58, 61, 200, 201, 202, 203, 212, 225, 226, 229, 242, 255 |
| Nintendo MMC2 / MMC4 | 9, 10 (CHR latches) |
| Konami | 21, 22, 23, 25 (VRC2/VRC4, all pin layouts, IRQ), 24, 26 (VRC6 with its 3 sound channels), 73 (VRC3), 75 (VRC1), 85 (VRC7 with FM sound) |
| Namco | 19 (Namco 129/163 with up to 8 wavetable channels and IRQ), 210 (175/340), 76, 88, 95, 154, 206 (108 family) |
| Sunsoft | 67 (Sunsoft 3), 68 (Sunsoft 4, ROM nametables), 69 (FME-7 / 5B with its 3 tone channels, noise and envelope), 89, 93 |
| Taito | 33, 48 (TC0190, mapper 48 with IRQ), 80, 207, 82 (X1-005 / X1-017) |
| Irem, Jaleco, Bandai | 32 (G-101), 65 (H3001), 18 (SS88006), 16, 153, 159 (FCG / LZ93D50 with the 24C01/24C02 EEPROM, saved in the `.sav`) |
| Tengen RAMBO-1 | 64, 158 |
| Other | 40, 42, 50 (SMB2j pirate conversions, with their IRQs), 112 (Asder) |
| MMC3 look-alikes (share the MMC3 core) | 12, 44, 45, 47, 49, 52, 74, 115, 118 (TxSROM), 119 (TQROM), 189, 191, 192, 194, 195, 205, 245, 250 |
| Second and third batch (`src/core_gmap3.inl`) | 28 (Action 53), 29, 39, 41, 59, 81, 91, 117, 143, 149, 156, 171, 193, 216, 227, 228, 231, 246; 6, 8, 17 (Front Fareast Magic Card, with IRQ), 15, 60, 108, 111 (GTROM), 125, 179, 188, 214, 230, 233, 234, 244; reset-button multicarts 60, 230, 233, 234 react to `softReset()`; 151 runs as VRC1 and 213 as 58 |

**Not supported** (loading shows "Mapper N is not supported"): 14, 27, 36-37, 43, 51, 53-57, 62, 83-84, 98-106, 109-110, 114, 116, 120-124, 126-132, 134-139, 141-142, 147, 150, 157, 160-170, 172-176, 178, 181-183, 187, 190, 196-199, 204, 208, 215, 217-224, 235-239, 243, 247-249, 251-254. NES 2.0 mappers above 255 are not supported either.
These are mostly obscure unlicensed boards, multicart ASICs with protection chips, and boards whose registers I could not reconstruct with any confidence
(for example 14, 36, 37, 43, 51, 57, 83, 105, 116, 136-139, 141, 147, 150, 157, 163-165, 187, 208, 235-239, 243, 252-254). Several numbers in the list
are also unassigned or only exist for non-NES hardware (Vs. System 99, etc.).

**Best-effort mappers.** These were reconstructed from memory of the NESdev wiki / other emulators without a second source and are the most likely to be
wrong in some detail: 6, 8, 15, 17, 41, 49, 60, 91, 108, 111, 117, 125, 179, 188, 214, 227, 228, 230, 233, 234, 244 (and the aliases 151 = VRC1, 213 = 58). If a game on one
of these misbehaves, suspect the mapper first.

How reliable is it? Banking, mirroring and IRQ behaviour of every mapper above is covered by `tests/mappers.cpp` (a synthetic ROM whose banks are numbered, driven
by the register sequences from the NESdev wiki, plus a garbage-write smoke run of every mapper under AddressSanitizer / UBSan, a save-state round trip, and random 6502 code
on each mapper). **No commercial ROM was available**, so none of this has been run against real games. Known simplifications:
no bus conflicts on discrete-logic boards; IRQ counters tick once per CPU cycle (accurate for the cycle counters, the scanline ones reuse the MMC3 timing model);
the expansion-audio levels (VRC6, VRC7, N163, 5B) are approximations of the wiki mixing notes, and the VRC7 FM is a simplified floating-point OPLL (right instrument table
and envelope shape, not bit exact); Datach (157) and the Famicom Jump-style barcode readers are absent; mapper 5-style PRG-RAM write protect is not modelled on the new boards.
Run the tests with `g++ -std=c++17 -I src tests/mappers.cpp -o mappers && ./mappers`.

## Study Box (Fukutake cassette learning system)

FlipNES emulates the Famicom **Study Box** (1986), an add-on with a built-in cassette player: the tape carries lessons as audio *and* data,
which the console reads back to draw screens while the narration plays. Very few emulators do this.

What you need (neither is included): the Study Box **BIOS** (a 262144 byte `StudyBox.bin`, headerless or iNES mapper 186) and a **`.studybox` tape**
(already-decoded page data plus the audio track; see the NESdev wiki "StudyBox file format").

1. File > Load Study Box BIOS... (remembered for next time). 2. File > Open a `.studybox` file (or drag it in; a tape opened first starts as soon as the BIOS is loaded).
3. Emulation > Study Box (tape): shows the page and tape time, rewinds, winds to the previous/next page, sets the tape audio level.

Emulated: the BIOS cartridge (256 KB banked ROM, 16 KB + 32 KB banked RAM, CHR-RAM, four separate nametables), the drive's serial command interface,
page seeking (`$00` restart page, `$01-$07` forward, `$41-$47` back, `$FF` next page), the 4800 bit/s tape bit stream with its 8-bit decoder and IRQ, and the
tape's audio track mixed into the console sound (gated by `$4202.2`, muted while winding). Tape audio supports WAV and **FLAC** tracks; an Ogg or MP3 track
still lets the lessons run, silently. Tape audio is only heard with the APU output mode (not the MIDI modes). Save states include the tape position.

Honest limits: the drive is modelled from reverse-engineering notes (NESdev wiki, the `studybox.org.txt` analysis attached to Mesen issue #587), not from
the real firmware, and **no real BIOS or tape was available for testing**. A few status bits are documented only as "unknown" (`$4201.4`, and the exact meaning of
`$4201.5`), the tape runs continuously from power-on at real speed (as the BIOS appears to expect), and winding time between pages is a guess (32x). If a real tape
misbehaves, that is where to look (`src/core_studybox.inl`, `sbWr` / `sbRd` / `sbCommand`).

### Converting a cassette recording inside FlipNES (File > Study Box recording (.wav) converter)

Record the tape to a stereo WAV (lesson data on the **right** channel, narration on the **left**, 44.1 kHz or better), then choose
**File > Study Box recording (.wav) converter > Convert a .wav recording of a tape to .studybox...** (or just drop the `.wav` on the window, or open it with File > Open).
Pick where to save the tape, wait for the progress window (about 15 s for a 30 minute tape), and answer Yes to open it straight away. The same submenu has:
the data channel (automatic tries the right channel, then the left), **Store the narration as FLAC** (on by default; lossless, no ffmpeg needed; 4x smaller than WAV on the
simulated test recording, and expect less on real speech than ffmpeg's `--flac` gets because the encoder here is a simple one) and the **page split length** (see "Known limits" below). If pages had read errors a `.report.txt` with one line per page is saved next to the tape.
It is the same decoder as `tools/wav2studybox.py` (`src/wav2studybox.cpp`, byte-for-byte identical output; `python3 tests/test_wav2sb.py` checks that), with the narration
taken from the other channel of the same file.

#### Preparing a .wav for the converter (same submenu: "Prepare a .wav for the converter...")

The converter wants a stereo recording with the lesson data (4800 bit/s, 2400 Hz lead-in tone) on the right channel and the narration on the left. This item gets a file into that shape:

- **Fix a recording**: data on the left or in a mono file is moved to the right, the data channel is levelled to a 90% peak, and rates below 44.1 kHz are resampled up to 44.1 kHz (higher rates are left alone). The other channel stays the narration.
- **Build a tape from a sound**: any sound becomes the narration on the left, and a generated data channel with pages is written on the right. The pages are the self-test pages of the synthetic test BIOS (`tools/mkstudybox.py`), or your own files if you turn on "Build: take the pages from my own files" (one file per page, taken in name order). The narration plays at the start of every page, or once at the start of the tape.

Mode **automatic** fixes a recording when a lead-in tone is found on either channel and builds a tape otherwise; the **Prepare settings** submenu forces either mode, picks the data channel and sets the page gap and the number of self-test pages. If the result would contain no tape signal, nothing is saved and you are told why. After saving it offers to run the converter on the new file. A built tape with self-test pages only does something with the synthetic test BIOS: this program does not know the packet format of real Study Box lessons, so own page files have to carry it. A page that ends in zero bytes may lose them in the converter (they look like the silence after the page).
`src/tapeprep.cpp` holds the logic and `python3 tests/test_tapeprep.py` tests it.

### Converting a cassette recording from the command line: `tools/wav2studybox.py`

If you have a recording of a real tape (stereo WAV, **lesson data on the right channel, narration on the left**, 44.1 kHz or better), convert it with

    python3 tools/wav2studybox.py tape.wav                       # writes tape.studybox
    python3 tools/wav2studybox.py tape.wav -o lesson1.studybox --flac    # narration stored as FLAC: ~5x smaller (needs ffmpeg)
    python3 tools/wav2studybox.py tape.wav --report              # just decode and report

It needs Python 3 + numpy. It finds the transitions in the data channel, follows tape-speed drift, locates each page (a long run of 0 bits, the ~2400 Hz lead-in,
ended by a single 1 bit), decodes the 4800 bit/s MFM (each byte = a 0 start bit + 8 data bits), and writes the `.studybox` with sample-accurate page offsets and the
left channel as the audio track. A swapped-channel recording is detected automatically; `--data-channel`, `--audio-channel`, `--audio-file` and `--leadin-bits` override things.
It prints one line per page with its length and any MFM clock-rule errors; pages that hit an unreadable spot are marked CUT.

Tested only on simulated recordings (`python3 tests/test_wav2studybox.py`, which also runs the result through the emulator): the six test pages decode byte-for-byte through
+-6% speed wobble, level drift, DC offset, hiss at 16% of the signal level and head-bandwidth smoothing, noise alone is refused, and it fails (as it should, with a report) at about
30% noise. **It has not been run on a real Fukutake tape - none was available.** Known limits: a zero run looks the same whether it is lead-in or zero bytes inside a page,
so pages are split at any run of at least `--leadin-bits` zero bits (default 1500 = 0.31 s) and zero bytes at the very end of a page are dropped; packet checksums are not verified;
a damaged page is cut at the damage rather than repaired (record the tape again or merge from two passes by hand).

Self-test (no BIOS needed): `extras/studybox_selftest/` holds a synthetic BIOS and tape generated by `tools/mkstudybox.py`. Load them as above: the screen turns **green**
if banking, nametables, CHR-RAM and the whole cassette protocol (all seven drive commands, IRQ-driven reading, tape end, audio) behave, **red** if not.
`g++ -std=c++17 -O2 -w tests/studybox.cpp src/nes_core.cpp -o /tmp/sbtest && /tmp/sbtest DIR` (DIR from `python3 tools/mkstudybox.py DIR --ffmpeg`) runs 22 checks.

## NES animations (`.nesanim`)

A `.nesanim` file plays an animated **GIF** (256x240, drawn with a NES palette) together with **NSF** audio and/or **PCM** audio from a `.wav`. Open it like a game
(File > Open, drag and drop). The picture is stored as NES palette indices; an NSF runs on the emulated 2A03 (through a small driver in a mapper 31 cartridge), PCM is mixed
into the output. Format description: `docs/NESANIM_FORMAT.md`.

**Making one** (Windows): File > **Convert a GIF (+ NSF / .wav) to .nesanim...** (or drop a `.gif` or `.nsf` on the window). Pick the GIF, optionally a tune (and song number)
and/or a `.wav`, choose how the picture and audio loop, and press Convert. The **palette detector** compares the GIF's colours with every palette FlipNES knows and picks the best
match ("Detect palette" shows the ranking); a GIF that is not 256x240 can be scaled to fit, stretched, centred or refused. Without Windows: `tools/nesanim_cli.cpp`.

**Playing**: Emulation > Animation shows the position, restarts the animation (also Ctrl+R), shows the file's information, switches the stored palette on or off, and sets the PCM
level. Save states, rewind, fast forward, screenshots, GIF recording and the display filters work as for a game.

Limits: NSF **expansion chips (VRC6, VRC7, FDS, MMC5, Namco 163, Sunsoft 5B) are not played** (the converter warns; the standard channels are); NSFs that load below $8000 are refused;
the Windows dialog was compiled and linked but could not be run when this was written (no Windows machine), while the converter, the palette detector and the playback are tested on Linux
(`python3 tests/test_nesanim.py`, needs numpy and Pillow: GIF decoding checked against Pillow, palette detection, timing, NSF INIT/PLAY/banks/speed/PAL, PCM pitch, level and sync,
the three loop modes, save states and 60 fuzzed files under ASan/UBSan).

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
build workflow is provided (the .wav converter and prepare dialogs, `src/win/wavconv.cpp`, and their menu wiring are in the same state: syntax-checked against stubs only; the converter itself, `src/wav2studybox.cpp`, was built and tested on Linux); if the compiler reports an error, it will be a small front-end one and the core is unaffected.

## Layout

    src/nes.h, nes_core.cpp, core_*.inl, data_gen.inc   portable emulation core (data_gen.inc is generated from the original by tools/gen_data.py)
    src/win/                                              Win32 front end: main, tools (hex/PPU/cheats/video dialogs), video, audio (waveOut), input (keyboard + XInput), util (zip/PNG/GIF/ini)
    src/wav2studybox.cpp/.h, src/win/wavconv.cpp          Study Box recording (.wav) -> .studybox converter (portable decoder + FLAC encoder) and its Windows dialogs
    src/tapeprep.cpp/.h                                   .wav preparation for the converter: fix a recording / build a tape from a sound (portable)
    src/nesanim.h/.inl, nesanim_conv.cpp/.h, core_anim.inl, src/win/animconv.cpp   .nesanim format, GIF/NSF/wav converter, playback, Windows dialog (tools/nesanim_cli.cpp = command line)
    ref/flipnes.js, ref/run_ref.js                        the original script and its headless runner (test oracle)
    tools/mkrom.py                                        6502 assembler + test ROM generator
    tests/                                                comparison, save-state, extras tests

## Default keys

Pad 1: arrows, Z = B, X = A, Shift = Select, Enter = Start. Pad 2: W/A/S/D, F = B, G = A, T = Start, Y = Select. Hold R to rewind.
Ctrl+O open, Ctrl+R reset, Ctrl+Shift+R power cycle, Pause pause, F5/F7 quick save/load, Tab fast-forward, F11 full screen, F12 screenshot, F9 GIF,
Ctrl+K cheats, Ctrl+H memory viewer, Ctrl+T PPU viewer, Ctrl+E tile editor (copy/paste tiles with Ctrl+C / Ctrl+V), Ctrl+D switch FDS disk side. Study Box: File > Load Study Box BIOS, then open a .studybox tape.
