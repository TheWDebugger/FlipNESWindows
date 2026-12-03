// FlipNES native core: public interface used by the Windows front end and the headless test runner.
// This is a line-by-line C++ port of the emulation core of FlipNES v1.95 (the HTML/JavaScript original).
#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace nes {

struct Hooks {
    void (*msg)(const char*) = nullptr;                  // status text
    void (*audio)(const float*, int) = nullptr;          // a batch of mono samples at the output rate
    void (*midi)(int, int, int) = nullptr;               // MIDI short message (status, data1, data2)
    void (*input)() = nullptr;                           // called when the game reads the controllers: refresh keys / keys2 with the newest button state
};
extern Hooks hooks;

// ---- video ----------------------------------------------------------------------------------------
extern uint32_t fb[256 * 240];       // 0xAABBGGRR, one entry per pixel
extern uint16_t pxi[256 * 240];      // NES palette index (+ emphasis bits 6-8), lets a palette change repaint a paused picture
extern uint32_t PAL[64];             // active 64 colour palette, 0xFFBBGGRR
void repaintFromIndices();           // refill fb from pxi after the palette changed
void setPaletteRGB(const uint32_t rgb[64]);   // 0x00RRGGBB entries

// ---- machine state shared with front end ----------------------------------------------------------
extern bool running, paused, ffw;
extern int keys, keys2;              // pad bits: A=1 B=2 Select=4 Start=8 Up=16 Down=32 Left=64 Right=128 (player 1 / 2)
extern int reg;                      // 0 NTSC, 1 PAL
extern double FT;                    // frame time in ms
extern int SL;                       // scanlines per frame
extern double cps;                   // CPU cycles per output sample
extern int mapper;
extern bool chrRam;
extern std::vector<uint8_t> prg, chr, sram;
extern uint8_t ram[2048], vram[2048], pram[32], oam[256];
extern std::string romName, romId;
extern int outMode;                  // 0 APU sound, 1 MIDI device, 2 off, 3 MarioNES MIDI
extern bool crushOn, swOn;
extern int epMode;                   // 0 auto, 1 always, 2 off
extern double epVol;
extern int epOn;
extern int byL8, bySpr;              // "bypass screen limits": show left 8 px / no 8 sprites per line limit
extern bool hasBattery;

// ---- lifecycle ------------------------------------------------------------------------------------
void init();                                           // call once
bool loadRom(const uint8_t* d, size_t n, std::string& err);   // .nes or .fds (an FDS BIOS must be set first)
bool isFdsDisk(const uint8_t* d, size_t n);
bool isFdsBios(const uint8_t* d, size_t n);
void hardReset();
void softReset();
void runFrame();
void setRegion(int r);
void setOutputRate(double hz);                          // audio output sample rate (sets cps)
void audioClear();                                     // tell the sink to drop buffered audio (call when the host clears its buffer)

// ---- palettes -------------------------------------------------------------------------------------------
size_t palPresetCount();
void palPresetInfo(size_t i, const char** group, const char** id, const char** name);
bool palPresetApply(const char* id, int tint, int hue);   // ids: orig, ntsc (uses tint/hue) and the presets above
const unsigned* captureCardPalette();                       // 64 x 0xRRGGBB, the 'capture card' filter's colours

// ---- save states ----------------------------------------------------------------------------------
std::vector<uint8_t> saveState();
bool loadState(const uint8_t* d, size_t n, std::string& err);

// ---- cheats ---------------------------------------------------------------------------------------
struct Cheat { std::string text, name; bool on = true; int kind = 0 /*0 gg,1 hex*/; int a = 0, v = 0, c = -1; };
// parses one line ("SXIOPO name" or "075A:09 name"); returns false and fills err on failure
bool cheatParse(const std::string& line, Cheat& out, std::string& err);
void cheatsApply(const std::vector<Cheat>& list);

// ---- FDS ------------------------------------------------------------------------------------------
void fdsSetBios(const uint8_t* d, size_t n, bool patchLook, std::string& info);
bool fdsHasBios();
int  fdsSideCount();
std::string fdsSideName(int i);
void fdsChangeSide(int side);                          // -1 ejects; takes effect through the drive model after a delay driven by the caller
void fdsInsertNow(int side);
bool fdsInserted();
int  fdsCurrentSide();
std::vector<uint8_t> fdsSaveDisk(bool& lost);
bool fdsIsActive();
extern bool fdsPatchOn;

// ---- cartridge RAM persistence --------------------------------------------------------------------
std::vector<uint8_t> romFileBytes();                   // the iNES image as loaded (for "Save ROM" after hex edits)
std::vector<uint8_t> buildRomWithEdits();              // rebuilds an iNES file from the current PRG/CHR data

// ---- movies (TAS) ---------------------------------------------------------------------------------
struct Movie {
    std::string fmt, rom, note;
    int n = 0; int pal = -1;                           // pal: -1 unknown, 0 NTSC, 1 PAL
    std::vector<uint8_t> cmd, p1, p2;
};
bool movieParseText(const std::string& txt, const std::string& fmt, Movie& m, std::string& err);
bool movieParseBK2(const std::string& log, const std::string& hdr, Movie& m, std::string& err);
bool movieParseRaw(const uint8_t* d, size_t n, bool two, Movie& m, std::string& err);
bool movieStart(const Movie& m, std::string& err);
void movieStop(bool quiet);
bool movieActive();
extern double tasOffset;                               // input offset in frames (fractions allowed)
extern int tasRamMode;                                 // 0 all $00, 1 FCEUX pattern, 2 all $FF
std::string movieStatus();                             // last status line

// ---- debugging helpers ----------------------------------------------------------------------------
int  ppuPeek(int addr);                                // PPU address space read without side effects
void ppuPoke(int addr, int val);
int  cpuPeek(int addr);                                // RAM, cartridge RAM and ROM windows only (no register side effects)
void cpuPoke(int addr, int val);
struct CpuRegs { int A, X, Y, sp, pc, p; int64_t cyc; int ctrl, mask, v, t; };
CpuRegs cpuRegs();

// ---- test hooks (headless runner) -----------------------------------------------------------------
double rawPdot();

} // namespace nes
// FlipNES native core: public interface used by the Windows front end and the headless test runner.
// This is a line-by-line C++ port of the emulation core of FlipNES v1.95 (the HTML/JavaScript original).
#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace nes {

struct Hooks {
    void (*msg)(const char*) = nullptr;                  // status text
    void (*audio)(const float*, int) = nullptr;          // a batch of mono samples at the output rate
    void (*midi)(int, int, int) = nullptr;               // MIDI short message (status, data1, data2)
    void (*input)() = nullptr;                           // called when the game reads the controllers: refresh keys / keys2 with the newest button state
};
extern Hooks hooks;

// ---- video ----------------------------------------------------------------------------------------
extern uint32_t fb[256 * 240];       // 0xAABBGGRR, one entry per pixel
extern uint16_t pxi[256 * 240];      // NES palette index (+ emphasis bits 6-8), lets a palette change repaint a paused picture
extern uint32_t PAL[64];             // active 64 colour palette, 0xFFBBGGRR
void repaintFromIndices();           // refill fb from pxi after the palette changed
void setPaletteRGB(const uint32_t rgb[64]);   // 0x00RRGGBB entries

// ---- machine state shared with front end ----------------------------------------------------------
extern bool running, paused, ffw;
extern int keys, keys2;              // pad bits: A=1 B=2 Select=4 Start=8 Up=16 Down=32 Left=64 Right=128 (player 1 / 2)
extern int reg;                      // 0 NTSC, 1 PAL
extern double FT;                    // frame time in ms
extern int SL;                       // scanlines per frame
extern double cps;                   // CPU cycles per output sample
extern int mapper;
extern bool chrRam;
extern std::vector<uint8_t> prg, chr, sram;
extern uint8_t ram[2048], vram[2048], pram[32], oam[256];
extern std::string romName, romId;
extern int outMode;                  // 0 APU sound, 1 MIDI device, 2 off, 3 MarioNES MIDI
extern bool crushOn, swOn;
extern int epMode;                   // 0 auto, 1 always, 2 off
extern double epVol;
extern int epOn;
extern int byL8, bySpr;              // "bypass screen limits": show left 8 px / no 8 sprites per line limit
extern bool hasBattery;

// ---- lifecycle ------------------------------------------------------------------------------------
void init();                                           // call once
bool loadRom(const uint8_t* d, size_t n, std::string& err);   // .nes or .fds (an FDS BIOS must be set first)
bool isFdsDisk(const uint8_t* d, size_t n);
bool isFdsBios(const uint8_t* d, size_t n);
void hardReset();
void softReset();
void runFrame();
void setRegion(int r);
void setOutputRate(double hz);                          // audio output sample rate (sets cps)
void audioClear();                                     // tell the sink to drop buffered audio (call when the host clears its buffer)

// ---- palettes -------------------------------------------------------------------------------------------
size_t palPresetCount();
void palPresetInfo(size_t i, const char** group, const char** id, const char** name);
bool palPresetApply(const char* id, int tint, int hue);   // ids: orig, ntsc (uses tint/hue) and the presets above
const unsigned* captureCardPalette();                       // 64 x 0xRRGGBB, the 'capture card' filter's colours

// ---- save states ----------------------------------------------------------------------------------
std::vector<uint8_t> saveState();
bool loadState(const uint8_t* d, size_t n, std::string& err);

// ---- cheats ---------------------------------------------------------------------------------------
struct Cheat { std::string text, name; bool on = true; int kind = 0 /*0 gg,1 hex*/; int a = 0, v = 0, c = -1; };
// parses one line ("SXIOPO name" or "075A:09 name"); returns false and fills err on failure
bool cheatParse(const std::string& line, Cheat& out, std::string& err);
void cheatsApply(const std::vector<Cheat>& list);

// ---- FDS ------------------------------------------------------------------------------------------
void fdsSetBios(const uint8_t* d, size_t n, bool patchLook, std::string& info);
bool fdsHasBios();
int  fdsSideCount();
std::string fdsSideName(int i);
void fdsChangeSide(int side);                          // -1 ejects; takes effect through the drive model after a delay driven by the caller
void fdsInsertNow(int side);
bool fdsInserted();
int  fdsCurrentSide();
std::vector<uint8_t> fdsSaveDisk(bool& lost);
bool fdsIsActive();
extern bool fdsPatchOn;

// ---- cartridge RAM persistence --------------------------------------------------------------------
std::vector<uint8_t> romFileBytes();                   // the iNES image as loaded (for "Save ROM" after hex edits)
std::vector<uint8_t> buildRomWithEdits();              // rebuilds an iNES file from the current PRG/CHR data

// ---- movies (TAS) ---------------------------------------------------------------------------------
struct Movie {
    std::string fmt, rom, note;
    int n = 0; int pal = -1;                           // pal: -1 unknown, 0 NTSC, 1 PAL
    std::vector<uint8_t> cmd, p1, p2;
};
bool movieParseText(const std::string& txt, const std::string& fmt, Movie& m, std::string& err);
bool movieParseBK2(const std::string& log, const std::string& hdr, Movie& m, std::string& err);
bool movieParseRaw(const uint8_t* d, size_t n, bool two, Movie& m, std::string& err);
bool movieStart(const Movie& m, std::string& err);
void movieStop(bool quiet);
bool movieActive();
extern double tasOffset;                               // input offset in frames (fractions allowed)
extern int tasRamMode;                                 // 0 all $00, 1 FCEUX pattern, 2 all $FF
std::string movieStatus();                             // last status line

// ---- debugging helpers ----------------------------------------------------------------------------
int  ppuPeek(int addr);                                // PPU address space read without side effects
void ppuPoke(int addr, int val);
int  cpuPeek(int addr);                                // RAM, cartridge RAM and ROM windows only (no register side effects)
void cpuPoke(int addr, int val);
struct CpuRegs { int A, X, Y, sp, pc, p; int64_t cyc; int ctrl, mask, v, t; };
CpuRegs cpuRegs();

// ---- test hooks (headless runner) -----------------------------------------------------------------
double rawPdot();

} // namespace nes
