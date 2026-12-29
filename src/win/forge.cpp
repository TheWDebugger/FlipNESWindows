#include "forge.h"
#include <commctrl.h>
#include <commdlg.h>
#include <algorithm>
#include <cmath>
#include <map>
#include "app.h"
#include "audio.h"
#include "input.h"
#include "../tasfile.h"
namespace forge {
namespace {
HWND wnd = nullptr, list = nullptr; nes::Movie mv; std::wstring rom;
std::map<int, std::vector<uint8_t>> keep;   // save states every 30 frames: state BEFORE that frame
double offset = 0;   // input offset of an imported movie (0 for movies made here)
int at = 0; bool playing = false, recording = false, dirty = false; double acc = 0; bool was[3] = {}, stopAtEnd = false;
const wchar_t* COL[17] = {L"Frame#", L"A", L"B", L"S", L"T", L"U", L"D", L"L", L"R", L"A", L"B", L"S", L"T", L"U", L"D", L"L", L"R"};
enum { B_PLAY = 1, B_BACK, B_STEP, B_REC, B_INS, B_DEL, B_RESET, B_NEW, B_OPEN, B_SAVE, B_HOME, B_END, B_UNDO, B_CLEAR, B_COPY, B_PASTE, B_MARK, B_SETBM, B_GOBM, B_ADD, C_RO, C_ALL, C_1P, C_2P, C_FOLLOW, E_NOTE, L_BM, L_HIST };
HWND noteBox, bmBox, histBox; int green = 0; bool loading = false;
std::map<int, std::wstring> marks;
struct Snap { nes::Movie m; std::map<int, std::wstring> marks; std::wstring what; };
std::vector<Snap> hist; Snap bm[10]; int bmAt[10] = {}; std::vector<uint8_t> clip[3];
bool checked(int id) { return IsDlgButtonChecked(wnd, id) == BST_CHECKED; }

void grow(int n) { while ((int)mv.p1.size() < n) { mv.p1.push_back(0); mv.p2.push_back(0); mv.cmd.push_back(0); } mv.n = (int)mv.p1.size(); }   // the list learns the new length in refresh(): telling it every frame is far too slow
void remember(const std::wstring& what) {   // call BEFORE changing the movie
    hist.push_back({mv, marks, what}); if (hist.size() > 100) hist.erase(hist.begin());
    SendMessageW(histBox, LB_RESETCONTENT, 0, 0); for (auto& h : hist) SendMessageW(histBox, LB_ADDSTRING, 0, (LPARAM)h.what.c_str());
    SendMessageW(histBox, LB_SETTOPINDEX, hist.size() - 1, 0);
}
void title() {
    std::wstring t = L"FrameForge - frame " + std::to_wstring(at) + L" / " + std::to_wstring(mv.n) + (recording ? L"  [REC]" : L"") + (dirty ? L" *" : L"");
    if (playing && at > 0) {   // the buttons of the row just used, because the list does not move while playing
        int f = std::max(0, (int)std::floor(at - 1 - offset + 1e-9));
        for (int p = 0; p < 2 && f < mv.n; p++) { t += p ? L"   P2 " : L"   P1 "; int v = (p ? mv.p2 : mv.p1)[f]; for (int i = 0; i < 8; i++) t += (v >> i) & 1 ? COL[i + 1] : L"."; }
    }
    SetWindowTextW(wnd, t.c_str());
}
void refresh() {
    const wchar_t* label = playing ? L"Pause" : L"Play"; wchar_t old[8] = L""; GetDlgItemTextW(wnd, B_PLAY, old, 8); if (lstrcmpW(old, label)) SetDlgItemTextW(wnd, B_PLAY, label);   // only on change: no flicker
    title();
    if (playing) return;   // the list is not redrawn during playback, see run()
    if (ListView_GetItemCount(list) != mv.n + 1) ListView_SetItemCountEx(list, mv.n + 1, LVSICF_NOSCROLL);
    if (checked(C_FOLLOW)) ListView_EnsureVisible(list, at, FALSE);
    InvalidateRect(list, nullptr, FALSE);
}
void powerOn() {   // same clean start as movie playback
    nes::Movie b; b.n = 1; b.pal = mv.pal; b.cmd = b.p1 = b.p2 = {0}; std::string e; nes::movieStart(b, e); nes::movieStop(true); at = 0;
}
void step() {
    recording = !checked(C_RO) && !loading;
    if (recording) {   // the rows this frame will read: the same row, or two of them with a fractional offset
        int row = std::max(0, (int)std::floor(at - offset + 1e-9)), last = std::max(row, (int)std::ceil(at - offset - 1e-9)); grow(last + 1);
        int a = checked(C_2P) ? -1 : input::poll(0, true), b = checked(C_1P) ? -1 : input::poll(checked(C_2P) ? 0 : 1, true);
        for (int i = row; i <= last; i++) { if (a >= 0) mv.p1[i] = (uint8_t)a; if (b >= 0) mv.p2[i] = (uint8_t)b; }
        dirty = true; keep.erase(keep.upper_bound(at), keep.end()); green = at; }
    if (at % 30 == 0 && !keep.count(at)) keep[at] = nes::saveState();
    grow(at + 1);
    if (offset != 0) nes::movieFrameAt(&mv, at, offset);   // imported movie: same timing as "Play movie from power-on"
    else { if (mv.cmd[at] & 2) nes::hardReset(); else if (mv.cmd[at] & 1) nes::softReset(); nes::keys = mv.p1[at]; nes::keys2 = mv.p2[at]; }
    nes::runFrame(); at++; green = std::max(green, at);
}
void seek(int f) {
    f = std::max(0, f);
    auto it = keep.upper_bound(std::max(0, f - 1)); std::string e;
    loading = true;
    if (it == keep.begin()) powerOn(); else { --it; if (nes::loadState(it->second.data(), it->second.size(), e)) at = it->first; else powerOn(); }
    while (at < f) step();
    loading = false; audio::clear(); repaintNow();
}
void edited(int frame) { if (offset < 0) frame = std::max(0, frame - (int)std::ceil(-offset) - 1); dirty = true; green = std::min(green, frame); keep.erase(keep.upper_bound(frame), keep.end()); if (frame < at) seek(at); refresh(); }
void fresh() { nes::movieStop(true); offset = 0; mv = nes::Movie(); mv.pal = nes::reg; mv.rom = U8(baseName(currentRomPath(), false)); keep.clear(); marks.clear(); hist.clear(); SendMessageW(histBox, LB_RESETCONTENT, 0, 0); green = 0; dirty = false; playing = false; ListView_SetItemCountEx(list, 1, 0); powerOn(); repaintNow(); }
bool discard() { return !dirty || MessageBoxW(wnd, L"Discard the unsaved movie?", L"FrameForge", MB_YESNO | MB_ICONWARNING) == IDYES; }

void file(bool save) {
    static const wchar_t* EXT[] = {L"fliptas", L"fm2", L"fm3", L"bk2", L"tasproj", L"r08", L"txt"};
    wchar_t p[MAX_PATH] = L""; OPENFILENAMEW of = {sizeof of}; of.hwndOwner = wnd; of.lpstrFile = p; of.nMaxFile = MAX_PATH;
    of.lpstrFilter = save ? L"FlipNES TAS (.fliptas)\0*.fliptas\0FCEUX (.fm2)\0*.fm2\0FCEUX TAS Editor (.fm3)\0*.fm3\0BizHawk (.bk2)\0*.bk2\0TAStudio (.tasproj)\0*.tasproj\0Console replay (.r08)\0*.r08\0Input log (.txt)\0*.txt\0"
                          : L"TAS movies\0*.fliptas;*.fm2;*.fm3;*.bk2;*.tasproj;*.tasproject;*.r08;*.txt\0";
    of.Flags = OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (!(save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of))) return;
    std::wstring path = p; std::string err;
    if (save) {
        if (extOf(path).empty()) path += std::wstring(L".") + EXT[std::max(1, std::min(7, (int)of.nFilterIndex)) - 1];
        auto d = tas::save(mv, U8(extOf(path)), offset == 0);
        if (d.empty() || !writeFile(path, d.data(), d.size())) { MessageBoxW(wnd, L"Could not save in that format.", L"FrameForge", MB_OK); return; }
        if (extOf(path) == L".fliptas") {   // markers travel with the native format
            std::string t(d.begin(), d.end()); if (offset != 0) t += "offset " + std::to_string(offset) + "\n"; for (auto& k : marks) t += "marker " + std::to_string(k.first) + " " + U8(k.second) + "\n"; writeFile(path, t.data(), t.size()); dirty = false; }
    } else {
        if (!discard()) return;
        std::vector<uint8_t> d; nes::Movie m; bool exact;
        if (!readFile(path, d) || !tas::load(d, U8(extOf(path)), m, exact, err)) { MessageBoxW(wnd, (L"Not loaded: " + W(err)).c_str(), L"FrameForge", MB_OK); return; }
        fresh(); mv = m; grow(mv.n);
        std::string t(d.begin(), d.end()); offset = exact ? 0 : cfg.getd("tas_offset", -2.5);
        { size_t o = t.find("\noffset "); if (extOf(path) == L".fliptas" && o != std::string::npos) offset = atof(t.c_str() + o + 8); } for (size_t i = t.find("\nmarker "); i != std::string::npos; i = t.find("\nmarker ", i + 1)) { int f, n = 0; if (sscanf(t.c_str() + i + 1, "marker %d %n", &f, &n) == 1 && n) { size_t a = i + 1 + n, b = t.find('\n', a); marks[f] = W(t.substr(a, b - a)); } }
    }
    refresh();
}
const int MAX_FRAMES = 1000000;   // about 4.6 hours
void addFrames() {
    playing = false; double v = 600;
    if (!tools::promptNumber(wnd, L"Add frames", L"Blank frames to add at the end (60 = 1 second):", v) || !(v >= 1)) return;
    int n = (int)std::min(v, (double)std::max(0, MAX_FRAMES - mv.n));
    if (n < 1) { MessageBoxW(wnd, L"The movie is already 1,000,000 frames long.", L"FrameForge", MB_OK); return; }
    remember(L"Add " + std::to_wstring(n) + L" frames"); grow(mv.n + n); dirty = true;
}
int selected(std::vector<int>& v) { v.clear(); for (int i = -1; (i = ListView_GetNextItem(list, i, LVNI_SELECTED)) >= 0;) v.push_back(i); if (v.empty()) v.push_back(at); return v[0]; }
void shift(int from, int by) { std::map<int, std::wstring> m; for (auto& k : marks) { if (by < 0 && k.first == from) continue; m[k.first >= from ? k.first + by : k.first] = k.second; } marks = m; }
void command(int id) {
    std::vector<int> v; int sel = selected(v), count = (int)v.size(), last = v.back();
    switch (id) {
        case B_PLAY: playing = !playing; acc = 0; stopAtEnd = at < mv.n; break;   // started at or past the end: keep running
        case B_BACK: playing = false; seek(at - 1); break;
        case B_STEP: playing = false; step(); repaintNow(); break;
        case B_HOME: playing = false; seek(0); break;
        case B_END: playing = false; seek(mv.n); break;
        case B_REC: CheckDlgButton(wnd, C_RO, checked(C_RO) ? BST_UNCHECKED : BST_CHECKED); break;
        case B_INS: remember(L"Insert at " + std::to_wstring(sel)); grow(sel); mv.p1.insert(mv.p1.begin() + sel, count, 0); mv.p2.insert(mv.p2.begin() + sel, count, 0); mv.cmd.insert(mv.cmd.begin() + sel, count, 0); shift(sel, count); grow(0); edited(sel); break;
        case B_DEL: remember(L"Delete at " + std::to_wstring(sel)); for (int i = count - 1; i >= 0; i--) if (v[i] < mv.n) { mv.p1.erase(mv.p1.begin() + v[i]); mv.p2.erase(mv.p2.begin() + v[i]); mv.cmd.erase(mv.cmd.begin() + v[i]); shift(v[i], -1); } grow(0); edited(sel); break;
        case B_CLEAR: remember(L"Clear at " + std::to_wstring(sel)); for (int f : v) if (f < mv.n) mv.p1[f] = mv.p2[f] = mv.cmd[f] = 0; edited(sel); break;
        case B_COPY: for (auto& c : clip) c.clear(); for (int f : v) if (f < mv.n) { clip[0].push_back(mv.p1[f]); clip[1].push_back(mv.p2[f]); clip[2].push_back(mv.cmd[f]); } break;
        case B_PASTE: if (!clip[0].empty()) { remember(L"Paste at " + std::to_wstring(sel)); grow(sel + (int)clip[0].size()); std::copy(clip[0].begin(), clip[0].end(), mv.p1.begin() + sel); std::copy(clip[1].begin(), clip[1].end(), mv.p2.begin() + sel); std::copy(clip[2].begin(), clip[2].end(), mv.cmd.begin() + sel); edited(sel); } break;
        case B_RESET: remember(L"Reset at " + std::to_wstring(sel)); grow(last + 1); mv.cmd[sel] ^= 1; edited(sel); break;
        case B_UNDO: if (!hist.empty()) { mv = hist.back().m; marks = hist.back().marks; hist.pop_back(); SendMessageW(histBox, LB_DELETESTRING, hist.size(), 0); grow(0); edited(0); } break;
        case B_MARK: { wchar_t b[128]; GetWindowTextW(noteBox, b, 128); if (marks.count(sel) && !b[0]) marks.erase(sel); else marks[sel] = b; dirty = true; } break;
        case B_SETBM: { int i = (int)SendMessageW(bmBox, LB_GETCURSEL, 0, 0); if (i < 0) break; bm[i] = {mv, marks, L""}; bmAt[i] = at + 1; std::wstring t = std::to_wstring(i) + L"  frame " + std::to_wstring(at); SendMessageW(bmBox, LB_DELETESTRING, i, 0); SendMessageW(bmBox, LB_INSERTSTRING, i, (LPARAM)t.c_str()); SendMessageW(bmBox, LB_SETCURSEL, i, 0); } break;
        case B_GOBM: { int i = (int)SendMessageW(bmBox, LB_GETCURSEL, 0, 0); if (i < 0 || !bmAt[i]) break; remember(L"Load branch " + std::to_wstring(i)); mv = bm[i].m; marks = bm[i].marks; playing = false; keep.clear(); green = 0; grow(0); seek(bmAt[i] - 1); dirty = true; } break;
        case B_ADD: addFrames(); break;
        case B_NEW: if (discard()) fresh(); break;
        case B_OPEN: playing = false; file(false); break;
        case B_SAVE: playing = false; file(true); break;
    }
    if (wnd) refresh();
}
// ---- drawing inputs by dragging -----------------------------------------------------------------------------
bool painting = false, paintOn = false; int paintF = 0, paintC = 0, paintMin = 0;
// The cell under a point, worked out from the row height so that it also works below the last row (dragging there makes the movie longer)
bool cellAt(int x, int y, int& f, int& c) {
    int top = ListView_GetTopIndex(list); RECT row; if (!ListView_GetItemRect(list, top, &row, LVIR_BOUNDS) || row.bottom <= row.top || y < row.top) return false;
    f = top + (y - row.top) / (row.bottom - row.top);
    int left = row.left; for (c = 0; c < 17; c++) { left += ListView_GetColumnWidth(list, c); if (x < left) return x >= row.left; }
    return false;
}
void paintLine(int f, int c) {   // every cell from the last one to this one, so a fast drag leaves no gaps
    int df = f - paintF, dc = c - paintC, steps = std::max(std::abs(df), std::abs(dc)), lo = std::min(f, paintF), hi = std::max(f, paintF);
    for (int i = 0; i <= steps; i++) {
        int pf = steps ? paintF + (int)std::lround((double)df * i / steps) : f, pc = steps ? paintC + (int)std::lround((double)dc * i / steps) : c;
        if (pf >= MAX_FRAMES || (pf >= mv.n && !paintOn)) continue;
        if (pf >= mv.n) grow(pf + 1);
        uint8_t& b = (pc <= 8 ? mv.p1 : mv.p2)[pf]; uint8_t bit = (uint8_t)(1 << ((pc - 1) % 8)), now = paintOn ? (uint8_t)(b | bit) : (uint8_t)(b & ~bit);
        if (now != b) { b = now; dirty = true; paintMin = std::min(paintMin, pf); }
    }
    paintF = f; paintC = c;
    if (ListView_GetItemCount(list) != mv.n + 1) ListView_SetItemCountEx(list, mv.n + 1, LVSICF_NOSCROLL | LVSICF_NOINVALIDATEALL);
    ListView_RedrawItems(list, lo, hi + 1); UpdateWindow(list);
}
void paintAt(int x, int y) {
    RECT rc, head; GetClientRect(list, &rc); GetWindowRect(ListView_GetHeader(list), &head); int minY = head.bottom - head.top + 1;
    int f, c; if (cellAt(x, std::max(minY, std::min(y, (int)rc.bottom - 2)), f, c) && c > 0) paintLine(f, c);
}
void paintEnd() {
    if (!painting) return; painting = false; KillTimer(list, 1); if (GetCapture() == list) ReleaseCapture();
    if (paintMin < MAX_FRAMES) edited(paintMin); else refresh();
}
LRESULT CALLBACK listProc(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    int x = (short)LOWORD(l), y = (short)HIWORD(l);
    if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK) {
        int f, c;
        if (cellAt(x, y, f, c) && c > 0 && f <= mv.n && f < MAX_FRAMES) {   // the Frame# column keeps the normal selecting
            SetFocus(h); ListView_SetItemState(h, -1, 0, LVIS_SELECTED | LVIS_FOCUSED); ListView_SetItemState(h, f, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            paintOn = !(f < mv.n && (((c <= 8 ? mv.p1 : mv.p2)[f] >> ((c - 1) % 8)) & 1));   // starting on a pressed cell erases
            remember(std::wstring(paintOn ? L"Draw " : L"Erase ") + COL[c] + L" from " + std::to_wstring(f));
            painting = true; paintF = f; paintC = c; paintMin = MAX_FRAMES; SetCapture(h); SetTimer(h, 1, 50, nullptr); paintLine(f, c); return 0;
        }
    }
    if (painting && msg == WM_MOUSEMOVE) { paintAt(x, y); return 0; }
    if (painting && msg == WM_TIMER && w == 1) {   // held above or below the list: scroll and keep drawing
        POINT p; GetCursorPos(&p); ScreenToClient(h, &p); RECT rc, head, row; GetClientRect(h, &rc); GetWindowRect(ListView_GetHeader(h), &head);
        int dir = p.y < head.bottom - head.top ? -1 : p.y >= rc.bottom ? 1 : 0;
        if (dir && ListView_GetItemRect(h, ListView_GetTopIndex(h), &row, LVIR_BOUNDS)) { ListView_Scroll(h, 0, dir * 2 * (row.bottom - row.top)); paintAt(p.x, p.y); }
        return 0;
    }
    if (painting && (msg == WM_LBUTTONUP || msg == WM_CAPTURECHANGED)) { paintEnd(); return 0; }
    if (msg == WM_NCDESTROY) { painting = false; RemoveWindowSubclass(h, listProc, id); }
    return DefSubclassProc(h, msg, w, l);
}
void layout(int w, int h) {
    int x = std::max(200, w - 240);
    MoveWindow(list, 0, 0, x, h, TRUE);
    auto put = [&](int id, int dx, int y, int cw, int ch) { MoveWindow(GetDlgItem(wnd, id), x + dx, y, cw, ch, TRUE); };
    put(100, 6, 4, 228, 66); put(C_RO, 16, 22, 200, 20); put(C_ALL, 16, 44, 60, 20); put(C_1P, 80, 44, 50, 20); put(C_2P, 134, 44, 50, 20);
    put(101, 6, 74, 228, 128); put(B_ADD, 14, 172, 212, 24); put(B_PLAY, 14, 92, 212, 28); const int tb[4] = {B_HOME, B_BACK, B_STEP, B_END}; for (int i = 0; i < 4; i++) put(tb[i], 14 + i * 54, 123, 50, 24); put(C_FOLLOW, 16, 150, 200, 20);
    put(102, 6, 206, 228, 72); put(E_NOTE, 14, 224, 212, 22); put(B_MARK, 14, 250, 212, 22);
    put(103, 6, 282, 228, 190); put(L_BM, 14, 300, 212, 138); put(B_SETBM, 14, 442, 104, 24); put(B_GOBM, 122, 442, 104, 24);
    put(104, 6, 476, 228, std::max(60, h - 480)); put(L_HIST, 14, 494, 212, std::max(30, h - 504));
    RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}
void build() {
    HMENU bar = CreateMenu();
    auto menu = [&](const wchar_t* name, std::initializer_list<std::pair<int, const wchar_t*>> items) { HMENU m = CreatePopupMenu(); for (auto& i : items) AppendMenuW(m, i.first ? MF_STRING : MF_SEPARATOR, i.first, i.second); AppendMenuW(bar, MF_POPUP, (UINT_PTR)m, name); };
    menu(L"&File", {{B_NEW, L"New project"}, {B_OPEN, L"Open / Import..."}, {B_SAVE, L"Save / Export..."}});
    menu(L"&Edit", {{B_UNDO, L"Undo\tCtrl+Z"}, {0, L""}, {B_COPY, L"Copy\tCtrl+C"}, {B_PASTE, L"Paste\tCtrl+V"}, {B_CLEAR, L"Clear\tDel"}, {B_INS, L"Insert frames\tIns"}, {B_DEL, L"Delete frames\tCtrl+Del"}, {B_RESET, L"Toggle reset"}, {B_ADD, L"Add frames..."}});
    menu(L"&Playback", {{B_PLAY, L"Play / Pause\t\\"}, {B_BACK, L"Frame back\t["}, {B_STEP, L"Frame advance\t]"}, {B_REC, L"Toggle read-only"}});
    SetMenu(wnd, bar);
    auto ctl = [&](const wchar_t* cls, const wchar_t* text, DWORD st, int id) { return tools::makeCtl(wnd, cls, text, st | WS_CLIPSIBLINGS, 0, 0, 10, 10, id); };
    const wchar_t* group[5] = {L"Recorder", L"Playback", L"Marker (selected frame)", L"Bookmarks / Branches", L"History (Ctrl+Z)"};
    ctl(L"BUTTON", L"Movie is Read-Only", BS_AUTOCHECKBOX, C_RO); ctl(L"BUTTON", L"All", BS_AUTORADIOBUTTON | WS_GROUP, C_ALL); ctl(L"BUTTON", L"1P", BS_AUTORADIOBUTTON, C_1P); ctl(L"BUTTON", L"2P", BS_AUTORADIOBUTTON, C_2P);
    const std::pair<int, const wchar_t*> bt[] = {{B_HOME, L"|<<"}, {B_BACK, L"<<"}, {B_PLAY, L"Play"}, {B_STEP, L">>"}, {B_END, L">>|"}, {B_MARK, L"Set marker (empty note removes)"}, {B_SETBM, L"Set bookmark"}, {B_GOBM, L"Load branch"}, {B_ADD, L"Add frames..."}};
    for (auto& b : bt) ctl(L"BUTTON", b.second, BS_PUSHBUTTON, b.first);
    ctl(L"BUTTON", L"Follow cursor", BS_AUTOCHECKBOX, C_FOLLOW); noteBox = ctl(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL, E_NOTE);
    bmBox = ctl(L"LISTBOX", L"", WS_BORDER | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, L_BM); histBox = ctl(L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_NOINTEGRALHEIGHT, L_HIST);
    for (int i = 0; i < 10; i++) { std::wstring t = std::to_wstring(i) + L"  (empty)"; SendMessageW(bmBox, LB_ADDSTRING, 0, (LPARAM)t.c_str()); bmAt[i] = 0; }
    SendMessageW(bmBox, LB_SETCURSEL, 0, 0);
    for (int i = 0; i < 5; i++) ctl(L"BUTTON", group[i], BS_GROUPBOX, 100 + i);
    CheckDlgButton(wnd, C_RO, BST_CHECKED); CheckDlgButton(wnd, C_ALL, BST_CHECKED); CheckDlgButton(wnd, C_FOLLOW, BST_CHECKED);
}
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_COMMAND && LOWORD(w) && LOWORD(w) < C_RO) { command(LOWORD(w)); SetFocus(list); return 0; }
    if (msg == WM_SIZE && list) { layout(LOWORD(l), HIWORD(l)); return 0; }
    if (msg == WM_CLOSE) { if (discard()) close(); return 0; }
    if (msg == WM_NOTIFY && list && ((NMHDR*)l)->hwndFrom == list) {   // list only: the buttons send NM_CUSTOMDRAW too, with a smaller struct
        NMHDR* n = (NMHDR*)l;
        if (n->code == NM_CUSTOMDRAW) {   // FCEUX colouring: green = already emulated, blue = playback cursor, cyan = marker
            NMLVCUSTOMDRAW* cd = (NMLVCUSTOMDRAW*)l;
            if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) return CDRF_NOTIFYSUBITEMDRAW;
            int f = (int)cd->nmcd.dwItemSpec; bool p2 = cd->iSubItem > 8;
            COLORREF c = f == at ? RGB(150, 190, 255) : f < green ? (p2 ? RGB(186, 232, 186) : RGB(210, 249, 211)) : (p2 ? RGB(232, 232, 240) : RGB(255, 255, 255));
            if (cd->iSubItem == 0 && marks.count(f)) c = RGB(175, 255, 255);
            cd->clrTextBk = c; cd->clrText = RGB(0, 0, 0); return CDRF_NEWFONT;
        }
        if (n->code == LVN_KEYDOWN) {
            int k = ((NMLVKEYDOWN*)l)->wVKey; bool ctrl = GetKeyState(VK_CONTROL) < 0;
            int id = k == VK_INSERT ? B_INS : k == VK_DELETE ? (ctrl ? B_DEL : B_CLEAR) : !ctrl ? 0 : k == 'Z' ? B_UNDO : k == 'C' ? B_COPY : k == 'V' ? B_PASTE : 0;
            if (id) command(id); return 0;
        }
        if (n->code == LVN_ITEMCHANGED) { int f = ListView_GetNextItem(list, -1, LVNI_SELECTED); static int shown = -1; if (f != shown) { shown = f; SetWindowTextW(noteBox, marks.count(f) ? marks[f].c_str() : L""); } return 0; }
        if (n->code == LVN_GETDISPINFOW) {
            LVITEMW& it = ((NMLVDISPINFOW*)l)->item; static wchar_t b[24]; b[0] = 0; int f = it.iItem, c = it.iSubItem;
            if (c == 0) _snwprintf(b, 24, L"%ls%07d%ls", f == at ? L">" : marks.count(f) ? L"*" : L" ", f, f < mv.n && (mv.cmd[f] & 1) ? L" R" : L"");
            else if (f < mv.n && (((c <= 8 ? mv.p1 : mv.p2)[f] >> ((c - 1) % 8)) & 1)) return lstrcpynW(b, COL[c], 24), it.pszText = b, 0;
            it.pszText = b;
        }
        if (n->code == NM_DBLCLK) {
            LVHITTESTINFO ht = {}; ht.pt = ((NMITEMACTIVATE*)l)->ptAction; ListView_SubItemHitTest(list, &ht); int f = ht.iItem, c = ht.iSubItem;
            if (f < 0) return 0;
            if (c == 0) { playing = false; seek(f); refresh(); }
        }
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}
}
bool active() { return wnd != nullptr; }
void close() { if (!wnd) return; HWND h = wnd; wnd = list = nullptr; playing = recording = false; keep.clear(); nes::movieStop(true); DestroyWindow(h); audio::clear(); }
void show(HWND owner) {
    if (wnd) { SetForegroundWindow(wnd); return; }
    WNDCLASSW wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hInst; wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.lpszClassName = L"FlipNESForge"; RegisterClassW(&wc);
    wnd = CreateWindowExW(0, wc.lpszClassName, L"FrameForge", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 920, 700, owner, nullptr, hInst, nullptr);
    build();
    list = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_OWNERDATA | LVS_SHOWSELALWAYS, 0, 0, 10, 10, wnd, nullptr, hInst, nullptr);
    SetWindowSubclass(list, listProc, 1, 0);
    ListView_SetExtendedListViewStyle(list, LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    for (int i = 0; i < 17; i++) { LVCOLUMNW c = {}; c.mask = LVCF_TEXT | LVCF_WIDTH; c.cx = i ? 34 : 90; c.mask |= LVCF_FMT; c.fmt = LVCFMT_CENTER; c.pszText = (LPWSTR)COL[i]; SendMessageW(list, LVM_INSERTCOLUMNW, i, (LPARAM)&c); }
    RECT rc; GetClientRect(wnd, &rc); layout(rc.right, rc.bottom); rom = currentRomPath(); fresh(); ShowWindow(wnd, SW_SHOW); refresh();
}
void run(double ms) {
    if (!wnd) return;
    if (currentRomPath() != rom) { close(); return; }
    HWND fg = GetForegroundWindow(); bool mine = fg == wnd || fg == hMain;
    const int key[3] = {VK_OEM_5, VK_OEM_4, VK_OEM_6};   // \ play/pause, [ back, ] forward
    for (int i = 0; i < 3; i++) { bool now = mine && (GetAsyncKeyState(key[i]) & 0x8000); if (now && !was[i]) command(B_PLAY + i); was[i] = now; }
    if (!playing || !wnd) return;
    acc = std::min(acc + ms, nes::FT * 3); bool ran = false;
    while (acc >= nes::FT) { step(); acc -= nes::FT; ran = true; if (checked(C_RO) && stopAtEnd && at >= mv.n) { playing = false; break; } }
    // Drawing the input list blocks the emulator long enough to make the game stutter, so while playing it is left alone: the title bar
    // shows the frame and the buttons instead, and the list jumps to the cursor when playback stops.
    static DWORD titleAt = 0;
    if (ran) { showFrames(ran); if (!playing) refresh(); else if (GetTickCount() - titleAt >= 100) { titleAt = GetTickCount(); title(); } }
}
}
