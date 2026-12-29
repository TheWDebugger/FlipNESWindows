#include "synth.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <vector>
#define STB_VORBIS_HEADER_ONLY
#include "third_party/stb_vorbis.c"
#define TSF_IMPLEMENTATION
#include "third_party/tsf.h"
#define TML_IMPLEMENTATION
#include "third_party/tml.h"
#define DR_WAV_IMPLEMENTATION
#include "third_party/dr_wav.h"
#define DR_FLAC_IMPLEMENTATION
#include "third_party/dr_flac.h"
#define DR_MP3_IMPLEMENTATION
#include "third_party/dr_mp3.h"
#undef STB_VORBIS_HEADER_ONLY
#include "third_party/stb_vorbis.c"

namespace fs = std::filesystem;
namespace synth {
namespace {
std::mutex mu;
tsf *apu = nullptr, *music = nullptr;
tml_message *song = nullptr, *cur = nullptr;
double songMs = 0; int sampleRate = 48000; std::atomic<bool> held{false};
int program[16] = {};
bool noDrums = false;   // a soundfont without a drum bank (voice fonts etc.)

std::string low(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }
bool slurp(const fs::path& p, std::vector<char>& d) {
    std::ifstream f(p, std::ios::binary); if (!f) return false;
    d.assign(std::istreambuf_iterator<char>(f), {}); return !d.empty() && d.size() < 0x7fffffff;
}

// ---- audio files -> mono float ------------------------------------------------------------------------
struct Smp { unsigned off = 0, len = 0, rate = 0; };
bool decode(const fs::path& p, std::vector<float>& pool, Smp& s) {
    std::vector<char> d; if (!slurp(p, d)) return false;
    std::string e = low(p.extension().u8string()); unsigned ch = 0, rate = 0; drwav_uint64 n = 0; std::vector<float> pcm;
    auto take = [&](float* x) { if (x) pcm.assign(x, x + n * ch); free(x); };
    if (e == ".flac") { drflac_uint64 m = 0; float* x = drflac_open_memory_and_read_pcm_frames_f32(d.data(), d.size(), &ch, &rate, &m, nullptr); n = m; take(x); }
    else if (e == ".mp3") { drmp3_config c = {}; drmp3_uint64 m = 0; float* x = drmp3_open_memory_and_read_pcm_frames_f32(d.data(), d.size(), &c, &m, nullptr); ch = c.channels; rate = c.sampleRate; n = m; take(x); }
    else if (e == ".ogg") { int c = 0, r = 0; short* x = nullptr; int m = stb_vorbis_decode_memory((const unsigned char*)d.data(), (int)d.size(), &c, &r, &x);
        if (m > 0) { ch = c; rate = r; n = m; pcm.resize((size_t)m * c); for (size_t i = 0; i < pcm.size(); i++) pcm[i] = x[i] / 32768.f; } free(x); }
    else take(drwav_open_memory_and_read_pcm_frames_f32(d.data(), d.size(), &ch, &rate, &n, nullptr));   // WAV, AIFF, W64, RF64
    if (pcm.empty() || !ch) return false;
    s.off = (unsigned)pool.size(); s.len = (unsigned)(pcm.size() / ch); s.rate = rate;
    for (unsigned i = 0; i < s.len; i++) { float v = 0; for (unsigned c = 0; c < ch; c++) v += pcm[(size_t)i * ch + c]; pool.push_back(v / ch); }
    pool.insert(pool.end(), 46, 0.f);
    return true;
}

// ---- SFZ ----------------------------------------------------------------------------------------------
typedef std::map<std::string, std::string> Ops;
int noteNum(const std::string& s) {
    if (s.empty()) return 0;
    static const int base[7] = {9, 11, 0, 2, 4, 5, 7};
    int c = std::tolower((unsigned char)s[0]); if (c < 'a' || c > 'g') return atoi(s.c_str());
    size_t i = 1; int n = base[c - 'a'];
    if (i < s.size() && s[i] == '#') { n++; i++; } else if (i < s.size() && s[i] == 'b') { n--; i++; }
    return (atoi(s.c_str() + i) + 1) * 12 + n;
}
// Expands #include / #define and strips comments.
std::string preprocess(const fs::path& p, const fs::path& root, Ops& defs, int depth) {
    std::vector<char> d; if (depth > 8 || !slurp(p, d)) return "";
    std::istringstream in(std::string(d.begin(), d.end())); std::string line, out;
    while (std::getline(in, line)) {
        size_t c = line.find("//"); if (c != std::string::npos) line.erase(c);
        std::istringstream w(line); std::string a, b, v; w >> a;
        if (a == "#define") { w >> b >> v; defs[b] = v; continue; }
        for (auto it = defs.rbegin(); it != defs.rend(); ++it)
            for (size_t at = 0; !it->first.empty() && (at = line.find(it->first, at)) != std::string::npos; at += it->second.size()) line.replace(at, it->first.size(), it->second);
        if (a == "#include") {
            size_t q = line.find('"'), r = line.rfind('"');
            if (r > q) out += preprocess(root / fs::u8path(line.substr(q + 1, r - q - 1)), root, defs, depth + 1);
            continue;
        }
        out += line + "\n";
    }
    return out;
}
void parseSfz(const std::string& text, std::vector<Ops>& regions) {
    Ops control, global, master, group, region; Ops* into = &global; bool open = false;
    auto flush = [&] {
        if (!open) return;
        Ops r = global; for (Ops* o : {&master, &group, &region}) for (auto& kv : *o) r[kv.first] = kv.second;
        r["sample"] = control["default_path"] + r["sample"]; regions.push_back(r); open = false;
    };
    std::istringstream in(text); std::string line;
    while (std::getline(in, line)) {
        std::istringstream w(line); std::string tok, last;
        while (w >> tok) {
            size_t h;
            while (!tok.empty() && tok[0] == '<' && (h = tok.find('>')) != std::string::npos) {
                std::string name = tok.substr(1, h - 1); tok.erase(0, h + 1); flush(); last.clear();
                if (name == "region") { region.clear(); into = &region; open = true; }
                else if (name == "group") { group.clear(); into = &group; }
                else if (name == "master") { master.clear(); group.clear(); into = &master; }
                else if (name == "global") { global.clear(); master.clear(); group.clear(); into = &global; }
                else if (name == "control") into = &control;
                else into = nullptr;
            }
            if (tok.empty() || !into) continue;
            size_t eq = tok.find('=');
            if (eq != std::string::npos) { last = tok.substr(0, eq); (*into)[last] = tok.substr(eq + 1); }
            else if (!last.empty()) (*into)[last] += " " + tok;   // file names with spaces
        }
    }
    flush();
}

// Builds a one-preset soundfont from SFZ regions (a plain sound file is a single region).
tsf* build(const std::vector<Ops>& regs, const fs::path& dir, bool loopWhole) {
    std::vector<float> pool; std::map<std::string, Smp> cache; std::vector<tsf_region> out;
    for (const Ops& o : regs) {
        auto has = [&](const char* k) { return o.count(k) != 0; };
        auto str = [&](const char* k) { auto i = o.find(k); return i == o.end() ? std::string() : i->second; };
        auto num = [&](const char* k, double def) { return has(k) ? atof(str(k).c_str()) : def; };
        if (str("trigger") == "release") continue;
        std::string file = str("sample"); std::replace(file.begin(), file.end(), '\\', '/');
        if (!cache.count(file)) { Smp s; if (!decode(dir / fs::u8path(file), pool, s)) s.len = 0; cache[file] = s; }
        Smp s = cache[file]; if (!s.len) continue;
        tsf_region r; tsf_region_clear(&r, TSF_TRUE);
        r.sample_rate = s.rate; r.pitch_keytrack = (int)num("pitch_keytrack", 100);
        if (has("key")) r.lokey = r.hikey = r.pitch_keycenter = noteNum(str("key"));
        if (has("lokey")) r.lokey = noteNum(str("lokey"));
        if (has("hikey")) r.hikey = noteNum(str("hikey"));
        if (has("pitch_keycenter")) r.pitch_keycenter = noteNum(str("pitch_keycenter"));
        r.lovel = (int)num("lovel", 0); r.hivel = (int)num("hivel", 127);
        r.tune = (int)num("tune", 0); r.transpose = (int)num("transpose", 0);
        r.attenuation = (float)-num("volume", 0); r.pan = (float)(num("pan", 0) / 200);
        r.offset = s.off + std::min<unsigned>((unsigned)num("offset", 0), s.len);
        r.end = s.off + (has("end") ? std::min<unsigned>((unsigned)num("end", 0) + 1, s.len) : s.len);
        std::string lm = str("loop_mode");
        r.loop_start = s.off + std::min<unsigned>((unsigned)num("loop_start", 0), s.len - 1);
        r.loop_end = s.off + std::min<unsigned>((unsigned)num("loop_end", s.len - 1), s.len - 1);
        if (lm == "loop_continuous" || loopWhole) r.loop_mode = TSF_LOOPMODE_CONTINUOUS;
        else if (lm == "loop_sustain") r.loop_mode = TSF_LOOPMODE_SUSTAIN;
        r.ampenv.delay = (float)num("ampeg_delay", 0); r.ampenv.attack = (float)num("ampeg_attack", 0);
        r.ampenv.hold = (float)num("ampeg_hold", 0); r.ampenv.decay = (float)num("ampeg_decay", 0);
        r.ampenv.sustain = (float)(num("ampeg_sustain", 100) / 100); r.ampenv.release = (float)num("ampeg_release", 0.03);
        out.push_back(r);
    }
    if (out.empty()) return nullptr;
    tsf* f = (tsf*)calloc(1, sizeof(tsf));
    f->presetNum = 1; f->presets = (tsf_preset*)calloc(1, sizeof(tsf_preset));
    f->presets[0].regionNum = (int)out.size();
    f->presets[0].regions = (tsf_region*)malloc(out.size() * sizeof(tsf_region));
    memcpy(f->presets[0].regions, out.data(), out.size() * sizeof(tsf_region));
    f->fontSamples = (float*)malloc(pool.size() * sizeof(float));
    memcpy(f->fontSamples, pool.data(), pool.size() * sizeof(float));
    f->outSampleRate = 48000;
    return f;
}

// The APU asks for programs 80/81/82 by duty cycle. In a General MIDI font 81 and 82 are a sawtooth and a
// calliope, which are not pulse waves, so use the square lead (80) for every duty there.
int apuProgram(tsf* f, int c, int p) {
    if (c > 1 || (p != 81 && p != 82)) return p;
    const char* n = tsf_bank_get_presetname(f, 0, 81);
    return n && low(n).find("saw") != std::string::npos ? 80 : p;
}
void resetChannels(tsf* f) { for (int c = 0; c < 16; c++) tsf_channel_set_presetnumber(f, c, apuProgram(f, c, program[c]), c == 9); }
// Moves a note the preset has no sample for by whole octaves to the nearest one it can play.
int fold(tsf* f, int c, int key) {
    int i = tsf_channel_get_preset_index(f, c); if (i < 0 || i >= f->presetNum) return key;
    const tsf_preset& p = f->presets[i];
    auto covered = [&](int k) { for (int r = 0; r < p.regionNum; r++) if (k >= p.regions[r].lokey && k <= p.regions[r].hikey) return true; return false; };
    if (covered(key)) return key;
    for (int d = 12; d < 128; d += 12) { if (covered(key + d)) return key + d; if (covered(key - d)) return key - d; }
    return key;
}
void apply(tsf* f, int status, int d1, int d2) {
    int c = status & 15;
    if (c != 9 && ((status & 0xf0) == 0x90 || (status & 0xf0) == 0x80)) d1 = fold(f, c, d1);
    switch (status & 0xf0) {
        case 0x90: if (d2) { tsf_channel_note_on(f, c, d1, d2 / 127.f); break; } [[fallthrough]];
        case 0x80: tsf_channel_note_off(f, c, d1); break;
        case 0xb0: tsf_channel_midi_control(f, c, d1, d2); break;
        case 0xc0: tsf_channel_set_presetnumber(f, c, d1, c == 9); break;
        case 0xe0: tsf_channel_set_pitchwheel(f, c, d1 | d2 << 7); break;
    }
}
// (call with mu held) The song gets its own voices and channels, sharing the samples.
void restartSong() {
    tsf_close(music); music = nullptr; cur = song; songMs = 0;
    if (!apu || !song) return;
    music = tsf_copy(apu); if (!music) return;
    tsf_set_output(music, TSF_MONO, sampleRate, -8.f); tsf_set_max_voices(music, 256);
    for (int c = 0; c < 16; c++) tsf_channel_set_presetnumber(music, c, 0, c == 9);
}
}

bool isSong(const std::string& e) { return e == ".mid" || e == ".midi" || e == ".rmi" || e == ".kar"; }
bool isInstrument(const std::string& e) {
    for (const char* x : {".sf2", ".sf3", ".sfo", ".sfz", ".wav", ".aif", ".aiff", ".flac", ".mp3", ".ogg"}) if (e == x) return true;
    return false;
}

bool loadInstrument(const fs::path& p, int rate, std::string& err) {
    std::string e = low(p.extension().u8string()); tsf* f = nullptr;
    if (e == ".sf2" || e == ".sf3" || e == ".sfo") { std::vector<char> d; if (slurp(p, d)) f = tsf_load_memory(d.data(), (int)d.size()); }
    else if (e == ".sfz") { Ops defs; std::vector<Ops> r; parseSfz(preprocess(p, p.parent_path(), defs, 0), r); f = build(r, p.parent_path(), false); }
    else if (isInstrument(e)) f = build({Ops{{"sample", p.filename().u8string()}}}, p.parent_path(), true);   // one sound, looped, root = middle C
    if (!f) { err = "no playable sound found in this file"; return false; }
    tsf_set_output(f, TSF_MONO, rate, -8.f); tsf_set_max_voices(f, 256);
    std::lock_guard<std::mutex> l(mu);
    tsf_close(music); music = nullptr; tsf_close(apu); apu = f; sampleRate = rate;
    noDrums = (e == ".sf2" || e == ".sf3" || e == ".sfo") && tsf_get_presetindex(apu, 128, 0) < 0;
    resetChannels(apu); restartSong();
    return true;
}
bool loadSong(const fs::path& p, std::string& err) {
    std::vector<char> d; tml_message* m = nullptr;
    if (slurp(p, d)) {
        static const char tag[] = "MThd";   // .rmi wraps the MIDI data in a RIFF header
        auto at = std::search(d.begin(), d.end(), tag, tag + 4);
        if (at != d.end()) m = tml_load_memory(&*at, (int)(d.end() - at));
    }
    if (!m) { err = "not a readable MIDI file"; return false; }
    std::lock_guard<std::mutex> l(mu);
    tml_free(song); song = m; restartSong(); return true;
}
void unloadSong() { std::lock_guard<std::mutex> l(mu); tml_free(song); song = cur = nullptr; tsf_close(music); music = nullptr; }
void unloadInstrument() { std::lock_guard<std::mutex> l(mu); tsf_close(music); music = nullptr; tsf_close(apu); apu = nullptr; }
bool hasInstrument() { std::lock_guard<std::mutex> l(mu); return apu != nullptr; }
bool midi(int status, int d1, int d2) {
    std::lock_guard<std::mutex> l(mu);
    if ((status & 0xf0) == 0xc0) program[status & 15] = d1;
    if (!apu) return false;
    if (noDrums && (status & 15) == 9 && (status & 0xf0) == 0x90) return true;   // no drum kit: stay quiet rather than sing the noise channel
    int type = status & 0xf0, c = status & 15;
    if (type == 0xc0) d1 = apuProgram(apu, c, d1);
    // TinySoundFont cubes the expression value, but APU volume is linear: send the cube root so 7/15 stays about half as loud.
    if (type == 0xb0 && d1 == 11) d2 = (int)std::lround(127 * std::cbrt(d2 / 127.0));
    apply(apu, status, d1, d2);
    // An APU channel plays one note at a time: don't let the preset's release tail ring under the next note.
    if (c < 3 && (type == 0x80 || (type == 0x90 && !d2))) tsf_channel_sounds_off_all(apu, c);
    return true;
}
void panic() { std::lock_guard<std::mutex> l(mu); if (apu) for (int c = 0; c < 16; c++) tsf_channel_note_off_all(apu, c); }
void setHeld(bool h) { held = h; }
void render(float* out, int frames) {
    std::lock_guard<std::mutex> l(mu);
    if (!apu || held) return;
    float buf[64];
    for (int at = 0; at < frames; at += 64) {
        int n = std::min(64, frames - at);
        tsf_render_float(apu, buf, n, 0); for (int i = 0; i < n; i++) out[at + i] += buf[i];
        if (!music) continue;
        for (; cur && cur->time <= songMs; cur = cur->next) {
            if (cur->type == TML_NOTE_ON) apply(music, 0x90 | cur->channel, (unsigned char)cur->key, (unsigned char)cur->velocity);
            else if (cur->type == TML_NOTE_OFF) apply(music, 0x80 | cur->channel, (unsigned char)cur->key, 0);
            else if (cur->type == TML_CONTROL_CHANGE) apply(music, 0xb0 | cur->channel, (unsigned char)cur->control, (unsigned char)cur->control_value);
            else if (cur->type == TML_PROGRAM_CHANGE) apply(music, 0xc0 | cur->channel, (unsigned char)cur->program, 0);
            else if (cur->type == TML_PITCH_BEND) tsf_channel_set_pitchwheel(music, cur->channel, cur->pitch_bend);
        }
        tsf_render_float(music, buf, n, 0); for (int i = 0; i < n; i++) out[at + i] += buf[i];
        songMs += n * 1000.0 / sampleRate;
        if (!cur && !tsf_active_voice_count(music)) restartSong();   // loop
        if (!music) break;
    }
}
}
