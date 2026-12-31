#pragma once
#include <windows.h>
#include <string>
namespace luawin {
void show(HWND owner);
bool handle(MSG& m);                  // true: the message belonged to the script window
void log(const std::string& text);    // append to the output box (lines separated by '\n')
bool canClose();                      // asks about unsaved changes; false = the user cancelled
}
