// Lua script window: editor, Run/Stop and output.
#include "luawin.h"
#include "../lua_host.h"
#include <commdlg.h>
#include <cstdio>
#include <algorithm>

namespace luawin {
enum { B_NEW = 1, B_OPEN, B_SAVE, B_SAVEAS, B_RUN, B_STOP, E_CODE, E_OUT };
static HWND wnd, code, out, btn[6];
static std::wstring path, pending;
static UINT cp = CP_UTF8;              // CP_ACP for files that are not valid UTF-8, so that saving does not damage them
static bool crlf = true, bom = false;

static std::wstring wide(const std::string& s, UINT page, DWORD flags = 0) {
    int n = MultiByteToWideChar(page, flags, s.data(), (int)s.size(), nullptr, 0); std::wstring w(n, 0);
    if (n) MultiByteToWideChar(page, flags, s.data(), (int)s.size(), &w[0], n); return w; }
static std::string narrow(const std::wstring& w, UINT page) {
    int n = WideCharToMultiByte(page, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr); std::string s(n, 0);
    if (n) WideCharToMultiByte(page, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr); return s; }
static std::wstring text() { int n = GetWindowTextLengthW(code); std::wstring w(n + 1, 0); n = GetWindowTextW(code, &w[0], n + 1); w.resize(n); return w; }
static void title() {
    bool dirty = SendMessageW(code, EM_GETMODIFY, 0, 0) != 0;
    std::wstring t = L"Lua script - " + (path.empty() ? std::wstring(L"untitled") : path.substr(path.find_last_of(L"\\/") + 1)) + (dirty ? L" *" : L"");
    SetWindowTextW(wnd, t.c_str()); }
static void setText(const std::wstring& w) { SetWindowTextW(code, w.c_str()); SendMessageW(code, EM_SETMODIFY, 0, 0); SendMessageW(code, EM_EMPTYUNDOBUFFER, 0, 0); title(); }
static void append(const std::wstring& s) {
    if (!out) { pending += s; if (pending.size() > 20000) pending.erase(0, pending.size() - 20000); return; }
    if (GetWindowTextLengthW(out) > 25000) SetWindowTextW(out, L"");
    int n = GetWindowTextLengthW(out); SendMessageW(out, EM_SETSEL, n, n); SendMessageW(out, EM_REPLACESEL, FALSE, (LPARAM)s.c_str()); }
void log(const std::string& t) { std::wstring w; for (wchar_t c : wide(t, CP_UTF8)) { if (c == L'\n') w += L'\r'; w += c; } append(w + L"\r\n"); }

static bool pick(bool save, std::wstring& p) {
    wchar_t f[MAX_PATH] = L""; OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.hwndOwner = wnd;
    o.lpstrFilter = L"Lua script (*.lua)\0*.lua\0All files\0*.*\0"; o.lpstrFile = f; o.nMaxFile = MAX_PATH; o.lpstrDefExt = L"lua";
    o.Flags = save ? OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR : OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (!(save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o))) return false; p = f; return true; }
static bool save(bool as) {
    std::wstring p = path; if ((as || p.empty()) && !pick(true, p)) return false;
    std::wstring t = text(); if (!crlf) t.erase(std::remove(t.begin(), t.end(), L'\r'), t.end());
    std::string s = (bom ? "\xEF\xBB\xBF" : "") + narrow(t, cp);
    BOOL lost = FALSE; if (cp == CP_ACP) { WideCharToMultiByte(cp, 0, t.data(), (int)t.size(), nullptr, 0, nullptr, &lost); if (lost) { cp = CP_UTF8; s = narrow(t, cp); } }
    FILE* f = _wfopen(p.c_str(), L"wb"); bool ok = f && fwrite(s.data(), 1, s.size(), f) == s.size(); if (f && fclose(f)) ok = false;
    if (!ok) { MessageBoxW(wnd, L"Could not save the script.", L"Lua script", MB_ICONERROR); return false; }
    path = p; SendMessageW(code, EM_SETMODIFY, 0, 0); title(); return true; }
bool canClose() {
    if (!wnd || !SendMessageW(code, EM_GETMODIFY, 0, 0)) return true;
    int r = MessageBoxW(wnd, L"Save the changes to this script?", L"Lua script", MB_YESNOCANCEL | MB_ICONQUESTION);
    return r == IDNO || (r == IDYES && save(false)); }
static void open() {
    std::wstring p; if (!canClose() || !pick(false, p)) return;
    FILE* f = _wfopen(p.c_str(), L"rb"); if (!f) { MessageBoxW(wnd, L"Could not open the script.", L"Lua script", MB_ICONERROR); return; }
    std::string s; char b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f);
    bom = s.compare(0, 3, "\xEF\xBB\xBF") == 0; if (bom) s.erase(0, 3);
    cp = s.empty() || !wide(s, CP_UTF8, MB_ERR_INVALID_CHARS).empty() ? CP_UTF8 : CP_ACP;
    crlf = s.find("\r\n") != std::string::npos;
    std::wstring w; wchar_t prev = 0; for (wchar_t c : wide(s, cp)) { if (c == L'\n' && prev != L'\r') w += L'\r'; w += c; prev = c; }
    path = p; setText(w); }
static void run() {   // runs what is in the editor, saved or not
    SetWindowTextW(out, L"");
    bool ok = luah::load(narrow(text(), cp), "script"); std::string m = luah::message();
    if (!m.empty()) log(m);
    if (ok) log("Script loaded. It runs while a game is running and not paused."); }
static void command(int id) {
    switch (id) {
        case B_NEW: if (canClose()) { path.clear(); cp = CP_UTF8; crlf = true; bom = false; setText(L""); } break;
        case B_OPEN: open(); break;
        case B_SAVE: save(false); break;
        case B_SAVEAS: save(true); break;
        case B_RUN: run(); break;
        case B_STOP: luah::stop(); { std::string m = luah::message(); if (!m.empty()) log(m); } log("Script stopped."); break;
    }
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_SIZE: { int W = LOWORD(l), H = HIWORD(l), outH = H / 4;
            for (int i = 0; i < 6; i++) MoveWindow(btn[i], 4 + i * 84, 4, 80, 26, TRUE);
            MoveWindow(code, 0, 34, W, std::max(0, H - 34 - outH - 4), TRUE); MoveWindow(out, 0, H - outH, W, outH, TRUE); return 0; }
        case WM_COMMAND:
            if (LOWORD(w) == E_CODE) { if (HIWORD(w) == EN_CHANGE) title(); }
            else if (LOWORD(w) < E_CODE) { command(LOWORD(w)); SetFocus(code); }
            return 0;
        case WM_SETFOCUS: SetFocus(code); return 0;
        case WM_CLOSE: if (canClose()) { SendMessageW(code, EM_SETMODIFY, 0, 0); ShowWindow(h, SW_HIDE); } return 0;   // the text is kept
    }
    return DefWindowProcW(h, m, w, l);
}
void show(HWND owner) {
    if (!wnd) {
        HINSTANCE hi = GetModuleHandleW(nullptr); WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = hi; c.lpszClassName = L"FlipNESLua";
        c.hCursor = LoadCursor(nullptr, IDC_ARROW); c.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); RegisterClassW(&c);
        wnd = CreateWindowExW(0, c.lpszClassName, L"Lua script", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 720, 600, owner, nullptr, hi, nullptr);
        static const wchar_t* N[6] = {L"New", L"Open...", L"Save", L"Save as...", L"Run (F5)", L"Stop"};
        for (int i = 0; i < 6; i++) btn[i] = CreateWindowExW(0, L"BUTTON", N[i], WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, wnd, (HMENU)(INT_PTR)(B_NEW + i), hi, nullptr);
        const DWORD E = WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_NOHIDESEL;
        code = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", E | ES_AUTOHSCROLL | WS_HSCROLL | ES_WANTRETURN, 0, 0, 0, 0, wnd, (HMENU)(INT_PTR)E_CODE, hi, nullptr);
        out = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", E | ES_READONLY, 0, 0, 0, 0, wnd, (HMENU)(INT_PTR)E_OUT, hi, nullptr);
        HFONT mono = CreateFontW(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
        SendMessageW(code, WM_SETFONT, (WPARAM)mono, TRUE); SendMessageW(out, WM_SETFONT, (WPARAM)mono, TRUE);
        for (HWND b : btn) SendMessageW(b, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
        SendMessageW(code, EM_SETLIMITTEXT, 0x7FFFFFFE, 0);
        UINT tab = 16; SendMessageW(code, EM_SETTABSTOPS, 1, (LPARAM)&tab);
        RECT r; GetClientRect(wnd, &r); SendMessageW(wnd, WM_SIZE, 0, MAKELPARAM(r.right, r.bottom));
        title(); append(pending); pending.clear();
    }
    ShowWindow(wnd, SW_SHOW); SetForegroundWindow(wnd); SetFocus(code);
}
bool handle(MSG& m) {
    if (!wnd || (m.hwnd != wnd && !IsChild(wnd, m.hwnd))) return false;
    if (m.message == WM_KEYDOWN) {
        bool ctrl = GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0;
        if (m.wParam == VK_F5) { run(); return true; }
        if (ctrl && m.wParam == 'S') { save(GetKeyState(VK_SHIFT) < 0); return true; }
        if (ctrl && m.wParam == 'O') { open(); return true; }
        if (ctrl && m.wParam == 'N') { command(B_NEW); return true; }
        if (ctrl && m.wParam == 'A') { SendMessageW(m.hwnd, EM_SETSEL, 0, -1); return true; }
    }
    TranslateMessage(&m); DispatchMessageW(&m); return true;
}
}
