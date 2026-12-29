#include "forge.h"
#include <commctrl.h>
#include <commdlg.h>
#include <algorithm>
#include <map>
#include "app.h"
#include "audio.h"
#include "input.h"
#include "../tasfile.h"
namespace forge {
namespace {
HWND wnd = nullptr, list = nullptr; nes::Movie mv; std::wstring rom;
std::map<int, std::vector<uint8_t>> keep;   // save states every 30 frames: state BEFORE that frame
int at = 0; bool playing = false, recording = false, dirty = false; double acc = 0; bool was[3] = {};
const wchar_t* COL[17] = {L"Frame#", L"A", L"B", L"S", L"T", L"U", L"D", L"L", L"R", L"A", L"B", L"S", L"T", L"U", L"D", L"L", L"R"};
enum { B_PLAY = 1, B_BACK, B_STEP, B_REC, B_INS, B_DEL, B_RESET, B_NEW, B_OPEN, B_SAVE, B_HOME, B_END, B_UNDO, B_CLEAR, B_COPY, B_PASTE, B_MARK, B_SETBM, B_GOBM, C_RO, C_ALL, C_1P, C_2P, C_FOLLOW, E_NOTE, L_BM, L_HIST };
HWND noteBox, bmBox, histBox; int green = 0; bool loading = false;
std::map<int, std::wstring> marks;
struct Snap { nes::Movie m; std::map<int, std::wstring> marks; std::wstring what; };
std::vector<Snap> hist; Snap bm[10]; int bmAt[10] = {}; std::vector<uint8_t> clip[3];
bool checked(int id) { return IsDlgButtonChecked(wnd, id) == BST_CHECKED; }

void grow(int n) { while ((int)mv.p1.size() < n) { mv.p1.push_back(0); mv.p2.push_back(0); mv.cmd.push_back(0); } mv.n = (int)mv.p1.size(); ListView_SetItemCountEx(list, mv.n + 1, LVSICF_NOSCROLL); }
void remember(const std::wstring& what) {   // call BEFORE changing the movie
    hist.push_back({mv, marks, what}); if (hist.size() > 100) hist.erase(hist.begin());
    SendMessageW(histBox, LB_RESETCONTENT, 0, 0); for (auto& h : hist) SendMessageW(histBox, LB_ADDSTRING, 0, (LPARAM)h.what.c_str());
    SendMessageW(histBox, LB_SETTOPINDEX, hist.size() - 1, 0);
}
void refresh() {
    if (checked(C_FOLLOW)) ListView_EnsureVisible(list, at, FALSE);
    SetDlgItemTextW(wnd, B_PLAY, playing ? L"||" : L">"); InvalidateRect(list, nullptr, FALSE);
    std::wstring t = L"FrameForge - frame " + std::to_wstring(at) + L" / " + std::to_wstring(mv.n) + (recording ? L"  [REC]" : L"") + (dirty ? L" *" : L""); SetWindowTextW(wnd, t.c_str());
}
void powerOn() {   // same clean start as movie playback
    nes::Movie b; b.n = 1; b.pal = mv.pal; b.cmd = b.p1 = b.p2 = {0}; std::string e; nes::movieStart(b, e); nes::movieStop(true); at = 0;
}
void step() {
    recording = !checked(C_RO) && !loading;
    if (recording) { grow(at + 1); if (!checked(C_2P)) mv.p1[at] = (uint8_t)input::poll(0, true); if (!checked(C_1P)) mv.p2[at] = (uint8_t)input::poll(checked(C_2P) ? 0 : 1, true); dirty = true; keep.erase(keep.upper_bound(at), keep.end()); green = at; }
    if (at % 30 == 0 && !keep.count(at)) keep[at] = nes::saveState();
    grow(at + 1);
    if (mv.cmd[at] & 2) nes::hardReset(); else if (mv.cmd[at] & 1) nes::softReset();
    nes::keys = mv.p1[at]; nes::keys2 = mv.p2[at]; nes::runFrame(); at++; green = std::max(green, at);
}
void seek(int f) {
    f = std::max(0, f);
    auto it = keep.upper_bound(std::max(0, f - 1)); std::string e;
    loading = true;
    if (it == keep.begin()) powerOn(); else { --it; if (nes::loadState(it->second.data(), it->second.size(), e)) at = it->first; else powerOn(); }
    while (at < f) step();
    loading = false; audio::clear(); repaintNow();
}
void edited(int frame) { dirty = true; green = std::min(green, frame); keep.erase(keep.upper_bound(frame), keep.end()); if (frame < at) seek(at); refresh(); }
void fresh() { mv = nes::Movie(); mv.pal = nes::reg; mv.rom = U8(baseName(currentRomPath(), false)); keep.clear(); marks.clear(); hist.clear(); SendMessageW(histBox, LB_RESETCONTENT, 0, 0); green = 0; dirty = false; playing = false; ListView_SetItemCountEx(list, 1, 0); powerOn(); repaintNow(); }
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
        auto d = tas::save(mv, U8(extOf(path)));
        if (d.empty() || !writeFile(path, d.data(), d.size())) { MessageBoxW(wnd, L"Could not save in that format.", L"FrameForge", MB_OK); return; }
        if (extOf(path) == L".fliptas") {   // markers travel with the native format
            std::string t(d.begin(), d.end()); for (auto& k : marks) t += "marker " + std::to_string(k.first) + " " + U8(k.second) + "\n"; writeFile(path, t.data(), t.size()); dirty = false; }
    } else {
        if (!discard()) return;
        std::vector<uint8_t> d; nes::Movie m; bool exact;
        if (!readFile(path, d) || !tas::load(d, U8(extOf(path)), m, exact, err)) { MessageBoxW(wnd, (L"Not loaded: " + W(err)).c_str(), L"FrameForge", MB_OK); return; }
        fresh(); mv = m; grow(mv.n);
        std::string t(d.begin(), d.end()); for (size_t i = t.find("\nmarker "); i != std::string::npos; i = t.find("\nmarker ", i + 1)) { int f, n = 0; if (sscanf(t.c_str() + i + 1, "marker %d %n", &f, &n) == 1 && n) { size_t a = i + 1 + n, b = t.find('\n', a); marks[f] = W(t.substr(a, b - a)); } }
        if (!exact) MessageBoxW(wnd, L"This movie came from another program. FrameForge plays it with no input offset, so it may desync. Tools > Movie playback applies your offset.", L"FrameForge", MB_OK);
    }
    refresh();
}
int selected(std::vector<int>& v) { v.clear(); for (int i = -1; (i = ListView_GetNextItem(list, i, LVNI_SELECTED)) >= 0;) v.push_back(i); if (v.empty()) v.push_back(at); return v[0]; }
void shift(int from, int by) { std::map<int, std::wstring> m; for (auto& k : marks) { if (by < 0 && k.first == from) continue; m[k.first >= from ? k.first + by : k.first] = k.second; } marks = m; }
void command(int id) {
    std::vector<int> v; int sel = selected(v), count = (int)v.size(), last = v.back();
    switch (id) {
        case B_PLAY: playing = !playing; acc = 0; break;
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
        case B_NEW: if (discard()) fresh(); break;
        case B_OPEN: playing = false; file(false); break;
        case B_SAVE: playing = false; file(true); break;
    }
    if (wnd) refresh();
}
void layout(int w, int h) {
    int x = std::max(200, w - 240);
    MoveWindow(list, 0, 0, x, h, TRUE);
    auto put = [&](int id, int dx, int y, int cw, int ch) { MoveWindow(GetDlgItem(wnd, id), x + dx, y, cw, ch, TRUE); };
    put(100, 6, 4, 228, 66); put(C_RO, 16, 22, 200, 20); put(C_ALL, 16, 44, 60, 20); put(C_1P, 80, 44, 50, 20); put(C_2P, 134, 44, 50, 20);
    put(101, 6, 74, 228, 70); const int tb[5] = {B_HOME, B_BACK, B_PLAY, B_STEP, B_END}; for (int i = 0; i < 5; i++) put(tb[i], 14 + i * 43, 92, 41, 24); put(C_FOLLOW, 16, 119, 200, 20);
    put(102, 6, 148, 228, 72); put(E_NOTE, 14, 166, 212, 22); put(B_MARK, 14, 192, 212, 22);
    put(103, 6, 224, 228, 190); put(L_BM, 14, 242, 212, 138); put(B_SETBM, 14, 384, 104, 24); put(B_GOBM, 122, 384, 104, 24);
    put(104, 6, 418, 228, std::max(60, h - 422)); put(L_HIST, 14, 436, 212, std::max(30, h - 446));
    RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}
void build() {
    HMENU bar = CreateMenu();
    auto menu = [&](const wchar_t* name, std::initializer_list<std::pair<int, const wchar_t*>> items) { HMENU m = CreatePopupMenu(); for (auto& i : items) AppendMenuW(m, i.first ? MF_STRING : MF_SEPARATOR, i.first, i.second); AppendMenuW(bar, MF_POPUP, (UINT_PTR)m, name); };
    menu(L"&File", {{B_NEW, L"New project"}, {B_OPEN, L"Open / Import..."}, {B_SAVE, L"Save / Export..."}});
    menu(L"&Edit", {{B_UNDO, L"Undo\tCtrl+Z"}, {0, L""}, {B_COPY, L"Copy\tCtrl+C"}, {B_PASTE, L"Paste\tCtrl+V"}, {B_CLEAR, L"Clear\tDel"}, {B_INS, L"Insert frames\tIns"}, {B_DEL, L"Delete frames\tCtrl+Del"}, {B_RESET, L"Toggle reset"}});
    menu(L"&Playback", {{B_PLAY, L"Play / Pause\t\\"}, {B_BACK, L"Frame back\t["}, {B_STEP, L"Frame advance\t]"}, {B_REC, L"Toggle read-only"}});
    SetMenu(wnd, bar);
    auto ctl = [&](const wchar_t* cls, const wchar_t* text, DWORD st, int id) { return tools::makeCtl(wnd, cls, text, st | WS_CLIPSIBLINGS, 0, 0, 10, 10, id); };
    const wchar_t* group[5] = {L"Recorder", L"Playback", L"Marker (selected frame)", L"Bookmarks / Branches", L"History (Ctrl+Z)"};
    ctl(L"BUTTON", L"Movie is Read-Only", BS_AUTOCHECKBOX, C_RO); ctl(L"BUTTON", L"All", BS_AUTORADIOBUTTON | WS_GROUP, C_ALL); ctl(L"BUTTON", L"1P", BS_AUTORADIOBUTTON, C_1P); ctl(L"BUTTON", L"2P", BS_AUTORADIOBUTTON, C_2P);
    const std::pair<int, const wchar_t*> bt[] = {{B_HOME, L"|<<"}, {B_BACK, L"<<"}, {B_PLAY, L">"}, {B_STEP, L">>"}, {B_END, L">>|"}, {B_MARK, L"Set marker (empty note removes)"}, {B_SETBM, L"Set bookmark"}, {B_GOBM, L"Load branch"}};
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
        if (n->code == NM_CLICK || n->code == NM_DBLCLK) {
            LVHITTESTINFO ht = {}; ht.pt = ((NMITEMACTIVATE*)l)->ptAction; ListView_SubItemHitTest(list, &ht); int f = ht.iItem, c = ht.iSubItem;
            if (f < 0) return 0;
            if (c > 0) { remember(L"Toggle " + std::wstring(COL[c]) + L" at " + std::to_wstring(f)); grow(f + 1); (c <= 8 ? mv.p1 : mv.p2)[f] ^= 1 << ((c - 1) % 8); edited(f); }
            else if (n->code == NM_DBLCLK) { playing = false; seek(f); refresh(); }
        }
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}
}
bool active() { return wnd != nullptr; }
void close() { if (!wnd) return; HWND h = wnd; wnd = list = nullptr; playing = recording = false; keep.clear(); DestroyWindow(h); audio::clear(); }
void show(HWND owner) {
    if (wnd) { SetForegroundWindow(wnd); return; }
    WNDCLASSW wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hInst; wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.lpszClassName = L"FlipNESForge"; RegisterClassW(&wc);
    wnd = CreateWindowExW(0, wc.lpszClassName, L"FrameForge", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 920, 700, owner, nullptr, hInst, nullptr);
    build();
    list = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_OWNERDATA | LVS_SHOWSELALWAYS, 0, 0, 10, 10, wnd, nullptr, hInst, nullptr);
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
    while (acc >= nes::FT) { step(); acc -= nes::FT; ran = true; if (checked(C_RO) && at >= mv.n) { playing = false; break; } }
    if (ran) { repaintNow(); refresh(); }
}
}
