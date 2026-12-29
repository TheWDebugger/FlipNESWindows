// g++ -std=c++17 -O1 -w tests/synth.cpp src/synth.cpp -o synthtest && ./synthtest [soundfont.sf2 ...]
#include "../src/synth.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
static float level() { float b[4800] = {}, m = 0; synth::render(b, 4800); for (float x : b) m = std::fmax(m, std::fabs(x)); return m; }
static void put(std::ofstream& f, uint32_t v, int n) { while (n--) { f.put((char)(v & 255)); v >>= 8; } }
static int fails = 0;
static void check(bool ok, const std::string& what) { printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str()); if (!ok) fails++; }
static void play(const std::string& file) {
    std::string err; bool ok = synth::loadInstrument(file, 48000, err); check(ok, "load " + file + " " + err);
    if (!ok) return;
    synth::midi(0x90, 60, 100); check(level() > 0.001f, "audible " + file); synth::midi(0x80, 60, 0); synth::panic();
}
int main(int argc, char** argv) {
    { std::ofstream f("t.wav", std::ios::binary); f << "RIFF"; put(f, 36 + 2000, 4); f << "WAVEfmt "; put(f, 16, 4); put(f, 1, 2); put(f, 1, 2); put(f, 26163, 4); put(f, 52326, 4); put(f, 2, 2); put(f, 16, 2); f << "data"; put(f, 2000, 4);
      for (int i = 0; i < 1000; i++) put(f, (uint16_t)(int16_t)(12000 * std::sin(i * 6.28318 / 100)), 2); }
    { std::ofstream f("t.sfz"); f << "#define $F t\n<group> loop_mode=loop_continuous // c\n<region> sample=$F.wav lokey=c0 hikey=g9 pitch_keycenter=c4\n"; }
    { std::ofstream f("t.mid", std::ios::binary); const unsigned char m[] = {'M','T','h','d',0,0,0,6,0,0,0,1,0,96,'M','T','r','k',0,0,0,12,0,0x90,60,100,96,0x80,60,0,0,0xff,0x2f,0}; f.write((const char*)m, sizeof m); }
    play("t.wav"); play("t.sfz");
    std::string err; check(synth::loadSong("t.mid", err), "load MIDI " + err); check(level() > 0.001f, "song audible");
    for (int i = 0; i < 40; i++) level(); check(level() >= 0, "song loops without crashing");
    synth::setHeld(true); check(level() == 0, "held is silent"); synth::setHeld(false); synth::unloadSong();
    for (int i = 1; i < argc; i++) play(argv[i]);
    synth::unloadInstrument(); check(!synth::midi(0x90, 60, 100), "falls through when unloaded");
    { std::ofstream f("bad.sf2"); f << "junk"; } check(!synth::loadInstrument("bad.sf2", 48000, err), "junk refused");
    return fails ? 1 : 0;
}
