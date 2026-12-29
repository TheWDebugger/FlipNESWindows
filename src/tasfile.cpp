#include "tasfile.h"
#include <sstream>
#include "win/util.h"
namespace tas {
namespace {
const char* FM = "RLDUTSBA";                                        // bit 7 .. bit 0
const char* BK[8] = {"Up", "Down", "Left", "Right", "Start", "Select", "B", "A"};
const int BKBIT[8] = {16, 32, 64, 128, 8, 4, 2, 1};
std::string pad(int v) { std::string s(8, '.'); for (int i = 0; i < 8; i++) if (v & (128 >> i)) s[i] = FM[i]; return s; }
int unpad(const std::string& s) { int v = 0; for (char c : s) for (int i = 0; i < 8; i++) if (c == FM[i]) v |= 128 >> i; return v; }
std::vector<uint8_t> bytes(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }
void le(std::string& s, uint32_t v, int n) { while (n--) { s += (char)(v & 255); v >>= 8; } }
uint32_t crc(const std::string& d) { uint32_t c = ~0u; for (unsigned char b : d) { c ^= b; for (int i = 0; i < 8; i++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1))); } return ~c; }
std::vector<uint8_t> zipStore(const std::vector<std::pair<std::string, std::string>>& files) {
    std::string z, dir;
    for (auto& f : files) {
        uint32_t at = (uint32_t)z.size(), c = crc(f.second), n = (uint32_t)f.second.size(), nl = (uint32_t)f.first.size();
        le(z, 0x04034b50, 4); le(z, 20, 2); le(z, 0, 8); le(z, c, 4); le(z, n, 4); le(z, n, 4); le(z, nl, 2); le(z, 0, 2); z += f.first + f.second;
        le(dir, 0x02014b50, 4); le(dir, 20, 2); le(dir, 20, 2); le(dir, 0, 8); le(dir, c, 4); le(dir, n, 4); le(dir, n, 4); le(dir, nl, 2); le(dir, 0, 8); le(dir, 0, 4); le(dir, at, 4); dir += f.first;
    }
    uint32_t at = (uint32_t)z.size(), k = (uint32_t)files.size();
    z += dir; le(z, 0x06054b50, 4); le(z, 0, 4); le(z, k, 2); le(z, k, 2); le(z, (uint32_t)dir.size(), 4); le(z, at, 4); le(z, 0, 2);
    return bytes(z);
}
bool loadFlip(const std::string& t, nes::Movie& m, std::string& err) {
    std::istringstream in(t); std::string line; m = nes::Movie(); m.fmt = "FLIPTAS";
    if (!std::getline(in, line) || line.rfind("FLIPTAS 1", 0) != 0) { err = "not a .fliptas version 1 file"; return false; }
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream w(line); std::string a, b; int count = 0, cmd = 0;
        if (line.rfind("rom ", 0) == 0) m.rom = line.substr(4);
        else if (line.rfind("pal ", 0) == 0) m.pal = line[4] == '1';
        else if (w >> count >> cmd >> a >> b) {
            if (count < 1 || count > 5000000 || m.cmd.size() + count > 5000000) { err = "bad frame count"; return false; }
            m.cmd.insert(m.cmd.end(), count, (uint8_t)cmd); m.p1.insert(m.p1.end(), count, (uint8_t)unpad(a)); m.p2.insert(m.p2.end(), count, (uint8_t)unpad(b));
        }
    }
    m.n = (int)m.cmd.size(); if (!m.n) err = "the file has no frames"; return m.n > 0;
}
}
bool isMovie(const std::string& e) { for (const char* x : {".fliptas", ".fm2", ".fm3", ".bk2", ".tasproj", ".tasproject", ".r08", ".txt"}) if (e == x) return true; return false; }

bool load(const std::vector<uint8_t>& d, const std::string& ext, nes::Movie& m, bool& exact, std::string& err) {
    std::string t(d.begin(), d.end()); exact = t.find("FlipNES FrameForge") != std::string::npos;
    if (ext == ".fliptas") { exact = true; return loadFlip(t, m, err); }
    if (ext == ".r08") return nes::movieParseRaw(d.data(), d.size(), true, m, err);
    if (ext == ".txt") return nes::movieParseBK2(t, "", m, err);
    if (ext == ".bk2" || ext == ".tasproj" || ext == ".tasproject") {
        std::vector<ZipEntry> es; std::string log, hdr;
        if (zipList(d, es)) for (auto& e : es) { std::vector<uint8_t> x; std::string n = lower(e.name);
            if (n == "input log.txt" && zipRead(d, e, x)) log.assign(x.begin(), x.end()); else if (n == "header.txt" && zipRead(d, e, x)) hdr.assign(x.begin(), x.end()); }
        if (log.empty()) { err = "no Input Log.txt inside this file"; return false; }
        exact = hdr.find("FlipNES FrameForge") != std::string::npos;
        return nes::movieParseBK2(log, hdr, m, err);
    }
    return nes::movieParseText(t, ext == ".fm3" ? "FM3" : "FM2", m, err);
}

std::vector<uint8_t> save(const nes::Movie& m, const std::string& ext, bool native) {
    // files tagged "FrameForge" load with no input offset; an imported movie that needs one must not get the tag
    const std::string author = native ? "FlipNES FrameForge" : "FlipNES";
    std::ostringstream o; int pal = m.pal == 1;
    if (ext == ".fliptas") {
        o << "FLIPTAS 1\nrom " << m.rom << "\npal " << pal << "\n# frames command(1=reset 2=power) player1 player2\n";
        for (int i = 0, j; i < m.n; i = j) { for (j = i + 1; j < m.n && m.cmd[j] == m.cmd[i] && m.p1[j] == m.p1[i] && m.p2[j] == m.p2[i] && !m.cmd[i]; j++) {}
            o << j - i << ' ' << (int)m.cmd[i] << ' ' << pad(m.p1[i]) << ' ' << pad(m.p2[i]) << '\n'; }
        return bytes(o.str());
    }
    if (ext == ".fm2" || ext == ".fm3") {
        o << "version 3\nemuVersion 22020\nrerecordCount 0\npalFlag " << pal << "\nromFilename " << m.rom << "\nguid 00000000-0000-0000-0000-000000000000\nfourscore 0\nport0 1\nport1 1\nport2 0\ncomment author " << author << "\n";
        for (int i = 0; i < m.n; i++) o << '|' << (int)m.cmd[i] << '|' << pad(m.p1[i]) << '|' << pad(m.p2[i]) << "||\n";
        return bytes(o.str());
    }
    if (ext == ".r08") { std::vector<uint8_t> r; for (int i = 0; i < m.n; i++) for (int v : {m.p1[i], m.p2[i]}) { int x = 0; for (int b = 0; b < 8; b++) if (v >> b & 1) x |= 128 >> b; r.push_back((uint8_t)x); } return r; }
    if (ext == ".bk2" || ext == ".tasproj" || ext == ".tasproject" || ext == ".txt") {
        o << "[Input]\nLogKey:#Reset|Power|";
        for (int p = 1; p <= 2; p++) { o << '#'; for (const char* n : BK) o << 'P' << p << ' ' << n << '|'; }
        o << '\n';
        for (int i = 0; i < m.n; i++) { o << '|' << (m.cmd[i] & 1 ? 'r' : '.') << (m.cmd[i] & 2 ? 'P' : '.') << '|';
            for (int v : {m.p1[i], m.p2[i]}) { for (int b = 0; b < 8; b++) o << (v & BKBIT[b] ? "UDLRSsBA"[b] : '.'); o << '|'; } o << '\n'; }
        o << "[/Input]\n";
        if (ext == ".txt") return bytes(o.str());
        std::string hdr = "MovieVersion BizHawk v2.0.0\nAuthor " + author + "\nPlatform NES\nCore NesHawk\nGameName " + m.rom + "\nPAL " + (pal ? "1" : "0") + "\nrerecordCount 0\n";
        return zipStore({{"Header.txt", hdr}, {"Input Log.txt", o.str()}, {"Comments.txt", ""}, {"Subtitles.txt", ""}});
    }
    return {};
}
}
