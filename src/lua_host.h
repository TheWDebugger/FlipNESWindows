#pragma once
#include <string>
namespace luah {
bool load(const std::string& src, const std::string& name); // false on error (see message())
void stop();
void beforeFrame();   // call right before nes::runFrame()
void afterFrame();    // call right after it
void event(const char* name);   // "reset" or "stateload" done by the user
void setInput(int mouseX, int mouseY, bool leftButton, const std::string& keysDown);   // keysDown: names separated by spaces
std::string message(); // newest script output or error, then cleared
}
