// FrameForge: the TAS maker (input grid, frame advance, rewind to any frame, export).
#pragma once
#include <windows.h>
namespace forge {
void show(HWND owner);
bool active();
void run(double ms);   // drives the emulator while the window is open
void close();
}
