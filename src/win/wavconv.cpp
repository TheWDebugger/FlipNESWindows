// Windows front end for the Study Box recording converter (src/wav2studybox.cpp): file dialogs, a progress window and the result summary.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX
#include "app.h"
#include "audio.h"
#include "../wav2studybox.h"
#include <commctrl.h>
#include <commdlg.h>
#include <algorithm>
#include <cstdio>

namespace tools {
namespace {

struct Job {
    std::vector<uint8_t> wav; w2s::Options opt; w2s::Result res;
    volatile LONG pct = 0, cancel = 0, done = 0; const char* volatile what = "Starting...";
};

DWORD WINAPI worker(LPVOID p) {
    Job* j = (Job*)p;
    w2s::convert(j->wav, j->opt, j->res, [j](double f, const char* w) { InterlockedExchange(&j->pct, (LONG)(f * 100.0)); j->what = w; return j->cancel == 0; });
    std::vector<uint8_t>().swap(j->wav);                                                                 // free the recording as soon as it has been read
    InterlockedExchange(&j->done, 1); return 0;
}

enum { ID_TEXT = 10, ID_BAR = 11 };
LRESULT CALLBACK progressProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Job* j = (Job*)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (j && ((m == WM_COMMAND && LOWORD(w) == IDCANCEL) || m == WM_CLOSE)) { InterlockedExchange(&j->cancel, 1); SetWindowTextW(GetDlgItem(h, ID_TEXT), L"Cancelling..."); return 0; }
    return DefWindowProcW(h, m, w, l);
}

bool askSavePath(HWND owner, const std::wstring& wavPath, std::wstring& out) {
    wchar_t path[MAX_PATH] = L""; std::wstring name = baseName(wavPath, false) + L".studybox"; wcsncpy(path, name.c_str(), MAX_PATH - 1);
    std::wstring dir = dirName(wavPath); OPENFILENAMEW of = {sizeof of}; of.hwndOwner = owner; of.lpstrFilter = L"Study Box tape (*.studybox)\0*.studybox\0"; of.lpstrFile = path; of.nMaxFile = MAX_PATH;
    of.lpstrInitialDir = dir.empty() ? nullptr : dir.c_str(); of.lpstrTitle = L"Save the converted tape as"; of.lpstrDefExt = L"studybox"; of.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (!GetSaveFileNameW(&of)) return false; out = path; return true;
}

}  // namespace

// Converts a Study Box cassette recording. Returns true when the .studybox was written AND the user wants it opened now (outPath is set then).
bool convertWavFile(HWND owner, const std::wstring& wavPath, std::wstring& outPath) {
    auto box = [&](const std::wstring& t, UINT style) { return MessageBoxW(owner, t.c_str(), L"Convert Study Box recording", style); };
    std::wstring dest; if (!askSavePath(owner, wavPath, dest)) return false;
    Job job; if (!readFile(wavPath, job.wav)) { box(L"Could not read " + wavPath, MB_OK | MB_ICONERROR); return false; }
    job.opt.dataChannel = cfg.geti("w2s_channel", -1); job.opt.flac = cfg.geti("w2s_flac", 1) != 0; job.opt.leadinBits = std::max(50, cfg.geti("w2s_split", 1500));

    WNDCLASSW wc = {}; if (!GetClassInfoW(hInst, L"FlipNESConvert", &wc)) { wc.lpfnWndProc = progressProc; wc.hInstance = hInst; wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.lpszClassName = L"FlipNESConvert"; RegisterClassW(&wc); }
    RECT r = {0, 0, 380, 108}; DWORD st = WS_CAPTION | WS_SYSMENU | WS_POPUP; AdjustWindowRect(&r, st, FALSE);
    HWND h = CreateWindowExW(WS_EX_DLGMODALFRAME, L"FlipNESConvert", L"Converting recording", st, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, owner, nullptr, hInst, nullptr);
    SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)&job);
    HWND text = makeCtl(h, L"STATIC", L"Starting...", 0, 12, 12, 356, 18, ID_TEXT); HWND bar = makeCtl(h, PROGRESS_CLASSW, L"", 0, 12, 36, 356, 18, ID_BAR); (void)text;
    SendMessageW(bar, PBM_SETRANGE32, 0, 100); makeCtl(h, L"BUTTON", L"Cancel", BS_DEFPUSHBUTTON | WS_TABSTOP, 293, 68, 75, 24, IDCANCEL);
    RECT orc; GetWindowRect(owner, &orc); SetWindowPos(h, nullptr, (orc.left + orc.right - (r.right - r.left)) / 2, (orc.top + orc.bottom - (r.bottom - r.top)) / 2, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    ShowWindow(h, SW_SHOW); EnableWindow(owner, FALSE); audio::setMuted(true);

    HANDLE th = CreateThread(nullptr, 0, worker, &job, 0, nullptr);
    if (!th) { EnableWindow(owner, TRUE); DestroyWindow(h); audio::setMuted(false); box(L"Could not start the conversion thread.", MB_OK | MB_ICONERROR); return false; }
    while (!job.done) {
        MSG msg; while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) { if (!IsDialogMessageW(h, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); } }
        if (!job.cancel) { SendMessageW(bar, PBM_SETPOS, (WPARAM)job.pct, 0); SetWindowTextW(GetDlgItem(h, ID_TEXT), W(job.what).c_str()); }
        MsgWaitForMultipleObjects(1, &th, FALSE, 80, QS_ALLINPUT);
    }
    WaitForSingleObject(th, INFINITE); CloseHandle(th);
    EnableWindow(owner, TRUE); SetForegroundWindow(owner); DestroyWindow(h); audio::clear(); audio::setMuted(false);

    const w2s::Result& res = job.res;
    if (!res.ok) { if (res.error != "Cancelled.") box(L"The recording could not be converted:\n\n" + W(res.error) + L"\n\n" + W(res.report), MB_OK | MB_ICONWARNING); else setStatus(L"Conversion cancelled."); return false; }
    if (!writeFile(dest, res.studybox.data(), res.studybox.size())) { box(L"Could not write " + dest, MB_OK | MB_ICONERROR); return false; }
    std::wstring msg = std::to_wstring(res.pages) + L" page(s), " + std::to_wstring(res.dataBytes) + L" bytes of lesson data.\nSaved " + baseName(dest, true) + L" (" + std::to_wstring((res.studybox.size() + 524288) / 1048576) + L" MB).";
    if (res.badPages) {
        std::wstring rep = dest + L".report.txt"; writeFile(rep, res.report.data(), res.report.size());
        msg += L"\n\n" + std::to_wstring(res.badPages) + L" page(s) had read errors or were cut short (see the clock errors / CUT notes in the report saved next to the tape: " + baseName(rep, true) + L"). The tape will still play, but those pages may be damaged.";
    }
    msg += L"\n\nOpen it in the emulator now?";
    setStatus(L"Converted " + baseName(wavPath, true) + L" to " + baseName(dest, true) + L".");
    if (box(msg, MB_YESNO | (res.badPages ? MB_ICONWARNING : MB_ICONINFORMATION)) == IDYES) { outPath = dest; return true; }
    return false;
}

}  // namespace tools
