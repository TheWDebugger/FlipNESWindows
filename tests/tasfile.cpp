// g++ -std=c++17 -w -Isrc -Itests/shim tests/tasfile.cpp src/tasfile.cpp src/win/util.cpp src/nes_core.cpp -o tasfiletest
#include <cstdio>
#include "../src/tasfile.h"
int main() {
    nes::Movie m; m.pal = 0; m.rom = "test"; int fails = 0;
    for (int i = 0; i < 600; i++) { m.p1.push_back((i * 7) & 255); m.p2.push_back(i / 100); m.cmd.push_back(i == 300 ? 1 : 0); } m.n = 600;
    for (const char* e : {".fliptas", ".fm2", ".fm3", ".bk2", ".tasproj", ".tasproject", ".r08", ".txt"}) {
        nes::Movie r; bool exact; std::string err; bool ok = tas::load(tas::save(m, e), e, r, exact, err) && r.n == m.n && r.p1 == m.p1 && r.p2 == m.p2 && (std::string(e) == ".r08" || r.cmd == m.cmd);
        printf("%s %s %s\n", ok ? "ok  " : "FAIL", e, err.c_str()); fails += !ok;
    }
    return fails;
}
