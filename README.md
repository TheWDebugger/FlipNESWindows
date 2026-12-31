# FlipNESWindows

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

## Custom instruments and MIDI music

**Audio > Load instrument** (or drop the file on the window) plays the APU's notes through your own sound: `.sf2`, `.sf3`, `.sfo`, `.sfz`, or a single `.wav`, `.aif`/`.aiff`, `.flac`, `.mp3`, `.ogg` (looped, treated as middle C).
**Audio > Play MIDI file as music** loops a `.mid`, `.midi`, `.rmi` or `.kar` through the loaded instrument. To hear only the music, set Audio > Output > Off.
SFZ support covers the common opcodes (key/velocity ranges, tuning, volume, pan, loops, amplitude envelope); samples are mixed to mono and filters/LFOs are ignored.
Decoders in `src/third_party`: TinySoundFont (MIT), stb_vorbis and dr_libs (public domain or MIT).

## 2A03 Sound Experiments

**Audio > 2A03 Sound Experiments** remaps the pulse duty cycles. *Swap duty cycles: 25% / 50%* behaves like the option in FCEUX and MesenCE: it acts on writes to `$4000`/`$4004` (so it takes effect at the game's next write) and leaves MMC5 alone.
There are more preset swaps, a custom mapping for each of the four duties, per-pulse switches, an MMC5 switch and a pulse 1 / pulse 2 duty exchange. All are off by default and are remembered.
The triangle and noise channels have no duty setting on real hardware. The experiments here play the triangle as a pulse or a skewed triangle, change how often the noise output is high, and force or swap the long/short noise mode.

## Lua scripts

**Lua > Script window...** edits scripts inside the emulator, with Run (F5), Stop, Save and an output box. **Lua > Run script...** runs FCEUX-style and Mesen-style scripts (Lua 5.4). Supported: CPU memory read/write, registers, joypads, frame loop and frame callbacks, basic drawing and text, in-memory savestates, pause and reset, memory read and write callbacks, reset and state-load events, and keyboard and mouse input.
Not supported yet: execute callbacks, PPU memory (sprite RAM and PRG ROM are available through `emu.memType` in Mesen-style scripts), `gui.gdoverlay`, savestate files, script windows. Lua 5.1 features removed in 5.4 (such as `setfenv`) do not work. Only run scripts you trust: they can read and write files.

## FrameForge (TAS maker)

Load a game, then **Tools > Movie (TAS) playback > FrameForge**. Click a cell to toggle a button, drag to draw inputs (start on a pressed cell to erase; drag past the bottom to make the movie longer), use **Add frames...** to append blank frames, double-click a frame number to jump to it.
`\` plays and pauses, `[` and `]` step one frame. Untick **Movie is Read-Only** to record the buttons you hold. The layout follows the FCEUX TAS Editor; markers are saved in `.fliptas` only, bookmarks and history last until you close the window.
Opens and saves `.fliptas`, `.fm2`, `.fm3`, `.bk2`, `.tasproj`, `.r08` and BizHawk input logs (`.txt`); `.tasproject` is read too.
Only inputs are stored (no TAS Editor or TAStudio markers, branches or greenzone). `.r08` cannot hold resets.

## What is ported

| Area | Status |
|---|---|
| CPU (all official + unofficial opcodes, bus-cycle accurate, interrupt polling, DMA/DMC conflicts), PPU (dot-accurate, sprite evaluation quirks, open bus), APU (all channels, DMC, frame counter) | ported 1:1 |
| Mappers 0, 1 (MMC1), 2, 3, 4 (MMC3), 5 (MMC5 with ExRAM/split/PCM/pulses), 63, 90 (J.Y. Company) | ported |
| **More mappers** (generic engine, `src/core_gmap*.inl`, `src/core_gaudio.inl`): see "Supported mappers" below | new, tested with synthetic ROMs only |
| **Nintendo Vs. System** (UniSystem arcade games): see "Vs. System" below | new, tested with synthetic ROMs only |
| Famicom Disk System: drive model, disk audio, side swapping, FlipNES boot logo patch, save disk image | ported (needs your own `disksys.rom`) |
| EPSM (YMF288: FM, SSG, rhythm) expansion audio, auto-detect | ported |
| NTSC/PAL, bitcrush, MIDI view of the APU (to a Windows MIDI device), pulse sweep toggle | ported |
| **MarioNES MIDI** (Audio > Output > MIDI output device): the sound scheme of MarioNES v1.5 through the Windows default MIDI synth (Microsoft GS Wavetable Synth): square 1/2 = GM program 80 Lead 1 (square), triangle = 74 Recorder, noise = 127 Gunshot, on MIDI channels 0-3, plain note on/off with no pitch bend or volume controller | new |
| Cheats: Game Genie and hex codes, per-game list | ported (Tools > Cheats) |
| TAS playback: FM2/FM3, BizHawk BK2, R08, input offset, power-on RAM patterns | ported (Tools > Movie) |
| Display filters: Flipnote (dithered / solid / 3D) with all its settings, CRT scanlines, aperture grille, CRT composite, NTSC bleed, LCD grid, Game Boy, Virtual Boy, greyscale, sepia, soft | ported |
| 15 palettes incl. FCEUX generator (tint/hue), load / save `.pal` | ported |
| Overscan, aspect ratios, integer scaling, GIF recording, screenshots, "bypass screen limits" (no sprite limit, left 8 px) | ported (GIF/PNG written natively) |
| **Assembler** (Tools > Assembler, Ctrl+Shift+A): 6502 assembler and disassembler with the syntax of the Mesen debugger's assembler, patches the running game, see "Assembler" below | new |
| Memory viewer / ROM hex editor (CPU, RAM, PRG, CHR, PPU, OAM, palette, find, go to, Save ROM), PPU viewer (nametables with scroll window, pattern tables, palettes) | new native versions |

Added for a desktop app: save-state slots 1-10 plus state files, battery-backed `.sav` files, recent games, `.zip` loading, drag & drop,
XInput gamepads (first = player 1, second = player 2) with a rebinding window, full screen, pause when inactive, fast-forward (hold Tab) and speed menu.

**Not ported** (these exist only in the browser version): the built-in Web-Audio MIDI synths, the capture-card filter, the tile editor, the
"extended view / full map" bypass screens, the per-colour palette editor, touch controls. (The hex and PPU viewers cover most of the editor's use.)

## Supported mappers

Hand-ported from the JavaScript original (checked frame by frame against it): 0, 1, 2, 3, 4, 5, 63, 90 (35/209/211 run on the 90 code, 155 on the MMC1 code, 213 on the 58 code, 151 on the VRC1 code, 27/183/252/253 on the VRC2/4 code).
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
| Fourth batch, written from the NESdev wiki pages | 36 (TXC 01-22000-400), 37 (SMB + Duck Hunt + World Class Track Meet), 43, 57, 62, 142 (KS202), 190; 27 (VRC4f wiring), 183 (VRC4e plus a `$6000` bank), 252 and 253 (VRC4e with CHR-RAM pages) run on the VRC2/4 code |

**Not supported** (loading shows "Mapper N is not supported"): 14, 51, 53-56, 83-84, 98-106, 109-110, 114, 116, 120-124, 126-132, 134-139, 141, 147, 150, 157, 160-170, 172-176, 178, 181-182, 187, 196-199, 204, 208, 215, 217-224, 235-239, 243, 247-249, 251, 254. NES 2.0 mappers above 255 are not supported either.
Most of these are obscure unlicensed boards or multicart ASICs with protection chips; some are unassigned or only exist for non-NES hardware (Vs. System 99, etc.).
Specs exist on the NESdev wiki for many of them (for example 14, 83, 105, 116, 134, 136-141, 150, 157, 163-165, 187, 196, 198, 199, 208, 215, 235-237, 243, 254), they simply have not been implemented yet.

**Checked against the NESdev wiki pages** (the implementation was written or corrected from the page, not from memory): 15, 27, 36, 37, 41, 43, 49, 57, 62, 91, 111, 117, 142, 183, 190, 227, 228, 230, 233, 234, 252, 253.
Mapper 230 power-up mode (Contra versus the 22-in-1 menu) is not documented; the code assumes Contra first and the reset button toggles. Mapper 49 ignores the MMC3 `$A001` write-protect gating of its `$6000` register.

**Best-effort mappers.** These were reconstructed from memory without a second source and are the most likely to be wrong in some detail:
6, 8, 17 (Front Fareast copier boards; the wiki page defers to a separate Super Magic Card article and trainer handling is not implemented), 60, 108, 125, 179, 188, 214, 244
(and the aliases 151 = VRC1, 213 = 58). If a game on one of these misbehaves, suspect the mapper first.

How reliable is it? Banking, mirroring and IRQ behaviour of every mapper above is covered by `tests/mappers.cpp` (a synthetic ROM whose banks are numbered, driven
by the register sequences from the NESdev wiki, plus a garbage-write smoke run of every mapper under AddressSanitizer / UBSan, a save-state round trip, and random 6502 code
on each mapper). **No commercial ROM was available**, so none of this has been run against real games. Known simplifications:
no bus conflicts on discrete-logic boards; IRQ counters tick once per CPU cycle (accurate for the cycle counters, the scanline ones reuse the MMC3 timing model);
the expansion-audio levels (VRC6, VRC7, N163, 5B) are approximations of the wiki mixing notes, and the VRC7 FM is a simplified floating-point OPLL (right instrument table
and envelope shape, not bit exact); Datach (157) and the Famicom Jump-style barcode readers are absent; mapper 5-style PRG-RAM write protect is not modelled on the new boards.
Run the tests with `g++ -std=c++17 -I src tests/mappers.cpp -o mappers && ./mappers`.

## Vs. System (Nintendo Vs. UniSystem arcade games)

Open a Vs. ROM like any other game. A file counts as a Vs. game when iNES header byte 7 bit 0 is set (NES 2.0: console type 1) or when its mapper is 99 or 151
(those only exist on Vs. boards, and many dumps leave the flag clear); Vs. boards that are listed as mapper 0 run as mapper 99, and mappers 1, 2, 4, 67, 68, 75/151 and 206 work through the normal mapper code. Written from the NESdev wiki pages "Vs. System",
"PPU palettes" and "NES 2.0" (`src/core_vs.inl`, hooks in the PPU and controller code, `tests/vs.cpp`).

What is emulated:

- **The RGB PPUs.** RP2C03/RC2C03 and RC2C05 share one palette; the four RP2C04-000x chips have their own scrambled palettes. Emphasis sets the chosen channel to full
  brightness (it does not dim the others), the odd-frame dot skip is off, and the RC2C05 swaps `$2000`/`$2001` and returns its identification value in the low bits of `$2002`.
  The Palette menu is ignored while a Vs. game is loaded.
- **Register order.** On a real RC2C05 board `$2000` and `$2001` are swapped, so original dumps of those games write PPUCTRL to `$2001`. Some dumps were patched for a normal PPU instead
  (the Vs. Super Mario Bros. `[a1]` dump tested here is one: it writes `$10` / `$90` to `$2000` and only looks right with the RP2C04-0004 palette). Plain iNES files cannot say which kind they
  are, so after loading a game that is guessed to be on an RC2C05, the emulator boots it with each register order in turn (at most 100 frames, instantly) and keeps the one that gets the
  background switched on; a game that works in the normal order is treated as a patched dump and uses the RP2C04-0004 palette. NES 2.0 headers are trusted as they are. The result is
  shown in the status bar and can be overridden in **Options > Vs. System** ("PPU registers swapped", "Palette / PPU type").
- **PPU type.** Taken from the NES 2.0 header when there is one. Plain iNES files have no PPU type, so it is guessed from the file name (the table covers the arcade
  titles listed in MAME's driver, for example "Vs. Excitebike (Japan)" or "Vs. Dr. Mario"); if the guess is wrong, or the name is unknown, pick the right chip in
  **Options > Vs. System > Palette / PPU type** (wrong chip = scrambled colours). The choice is remembered per game.
- **Controls.** `5` / `6` insert a coin in slot 1 / 2 (the coin line stays high for 3 frames), hold `9` for the service button. Menu: **Options > Vs. System**.
  Player 1's pad is read on `$4016` (right stick) by default; NES 2.0 files that declare "player 1 on `$4017`" are honoured, and there is a menu switch for it.
  The Vs. sticks have buttons "1" / "2" in the position where a NES pad has Select, so Start is read there (switchable, see below).
- **DIP switches 1-8** as check items in the same menu (OFF = 0, ON = 1 on the bus), remembered per game. They all start OFF; the games' DIP tables are not built in,
  so look up the settings you want (credits per coin, difficulty, ...) in the game's manual or MAME's DIP list.
- **Memory.** Four-screen nametable RAM (4 KB) for every Vs. board, 8 KB work RAM at `$6000`, `$4016` bit 2 as the CHR bank switch (mapper 99).

Not supported: **DualSystem** games (two consoles / two screens, NES 2.0 hardware types 5 and 6; these are refused with a message); the **protection chips** of
RBI Baseball, TKO Boxing, Super Xevious and Ice Climber (Japan) (hardware types 1-4; they load, the menu says the chip is missing, and they will most likely not work,
because the chips' behaviour could not be found in any documentation available while writing this); the 40 KB Vs. Gumshoe image (the loader only reads PRG sizes in
16 KB units, although mapper 99 has the banking for it).

Assumptions that could not be checked without hardware or more ROMs: DIP switches read as 1 when ON; the file-name table, including the PPU types it assigns to Mighty Bomb Jack
(RC2C05-02) and Gumshoe (RC2C05-03); and the coin pulse length. Besides the one real ROM described below, only synthetic ROMs have been run: `tests/vs.cpp` checks the register bits, palettes,
the PPU variants, detection, coin / service / DIP behaviour, the nametable RAM, mapper 99, the register-order probe (with a small hand-assembled program for each order) and state saving.
One real ROM has been run: a Vs. Super Mario Bros. dump (`VS Super Mario Bros. (VS) [a1]`, mapper 99, flag not set). It is detected, boots, shows the correct colours with the
RP2C04-0004 palette, takes a coin (`CREDIT 01`), starts a 1-player game with Start (so reading Start as the Vs. button "1" is confirmed for this game; the menu item "Start works as the Vs. button 1" turns it
off), and plays (running, jumping, scrolling). Everything else about the other games is untested.

## Assembler (Tools > Assembler, Ctrl+Shift+A)

A 6502 assembler modelled on the one in the Mesen debugger ("Edit Selected Code"). Type code in the left box; it is assembled as you type and the right box shows the address and bytes
of every line (or the error). **Apply to game** writes the bytes at the start address into the running game: PRG ROM is patched in the image that the memory viewer edits and
**Save ROM...** writes out (into the bank that is mapped at that moment), RAM and work RAM are written directly, FDS disk RAM too. **Undo last apply** restores the old bytes.
**Load code from game** puts the disassembly of N instructions at the start address into the editor; edit a few lines and Apply: a shorter result is padded with NOP (option),
a longer one asks before it overwrites the next instructions. Ctrl+Enter applies. Not writable: PPU / APU registers, ROM above FDS RAM, the Study Box.

Syntax (as in Mesen): any case; `#$12 #18 #%00010010` immediate; `$12` / `$12,X` / `$12,Y` zero page (1-2 hex digits); `$1234`, `$1234,X`, `$1234,Y` absolute (3-4 digits);
`($12,X)`, `($12),Y`, `($1234)`; `ASL A` or `ASL`; `name:` labels (forward references work, two passes); branches take a label or an address and become relative offsets
(a 1 byte operand is used as the raw offset); `.byte $12,$34` (`.db`); `;` comments; official and unofficial opcodes (`SLO`, `LAX`, `DCP`, ...; the `*` the disassembler
prints after them is accepted). The error categories are Mesen's (invalid instruction, operand out of range, unknown label, relative jump out of range, ...), with the line number.
Additions that Mesen does not have: `.word` / `.dw`, `.org $addr` (several blocks), `label+1`, `#<label` / `#>label`, `'c'` and `"text"` in `.byte`, alias names (`ISB`, `ASO`, ...).
One deliberate difference: Mesen emits a 1 byte operand for `JMP $10`; this assembler widens it to the 2 byte absolute form. The code is `src/asm6502.cpp` (portable, tested by
`tests/asm.cpp`: every opcode round-trips through the disassembler, plus syntax, label, error and patching tests); it is a new implementation, not a copy of Mesen's GPL code.

## Capture-card and NTSC composite filters (Filter menu)

Two filters that imitate a real NES recorded through a capture card, measured from a recording of Super Mario Bros. (`NES_capture_card_test.mp4`, 852x480):

- **Capture card (4:3 with side bars)**: the NES picture at 2.305 capture pixels per NES pixel (590 px wide), starting 31 px into a 640 px, 4:3 picture area that has 106 px of pure black on each side
  (852x480 in all), with the border of that area filled with the backdrop colour. Every NES line becomes two rows (no scanline gaps), shifted up by 5 rows like the footage, black at the very bottom.
  The softness is a fitted model of the footage: luma blurred by sigma 0.84 px horizontally and 0.55 px vertically, chroma 1.8 px / 1.3 px, a little sharpening. Colours are not touched: the capture in the video
  matches the default `hw` palette (sky within 4 of it, brick within 8), so the filter just uses whichever palette is selected.
- **Capture card + NES NTSC composite (RF look)**: the same, with a Blargg-style (`nes_ntsc`) NTSC composite stage in front. The PPU's raw palette indices are turned into the NES's 12-phase composite waveform, with a
  colour phase that moves 1/3 of a cycle every line and flips with the frame, and decoded again by averaging over one colour cycle. That gives the usual artifact colours, colour fringing and moving dot crawl.
  The hue, saturation and levels of the decode are calibrated so flat colours land on the `hw` palette (the selected palette is ignored here, as in Blargg's filter). On Vs. System games, whose RGB PPU has no
  composite colours, the stage modulates the RGB picture instead, so the same look works there.

These filters ignore the Overscan crop and Aspect settings (the picture, bars included, is the 852:480 frame; the window resizes to it), and screenshots and GIFs capture the filtered picture with its bars.
Cost is about 6 ms (plain) and 9 ms (NTSC) per frame on one core.

What was verified: against six frames of the footage the plain filter's error is 135 (mean squared, 0-255 scale; a model fitted frame by frame reaches about 130, and H.264 noise sets the floor), the bars are exactly 0,
and the geometry was checked on castle levels where the ceiling spans the full NES width. What is a judgement call: the NTSC variant is not meant to reproduce the (artifact-free) footage, it is the Blargg-style
look you asked to have combined with it, so it uses lighter capture-stage blur (sigma 0.5 / 0.9) because the composite stage already softens; and no RF recording was available, so there is no measured "RF" look beyond the composite
decode. `tests/capture.cpp` (33 checks: geometry, bars, flat colours, artifacts, dot crawl, RGB path, speed) builds on Linux: `g++ -O2 -std=c++17 -I src/win tests/capture.cpp -o capture && ./capture`.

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
    src/asm6502.cpp/.h                                    6502 assembler + disassembler (portable); tests/asm.cpp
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
Ctrl+K cheats, Ctrl+H memory viewer, Ctrl+Shift+A assembler, Ctrl+T PPU viewer, Ctrl+E tile editor (copy/paste tiles with Ctrl+C / Ctrl+V), Ctrl+D switch FDS disk side. Study Box: File > Load Study Box BIOS, then open a .studybox tape.
Vs. System games: 5 / 6 insert a coin, hold 9 for the service button, DIP switches and PPU type under Options > Vs. System.
