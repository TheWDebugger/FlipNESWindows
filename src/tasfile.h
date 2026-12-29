// Reading and writing TAS movies: .fliptas, .fm2, .fm3, .bk2, .tasproj/.tasproject, .r08, BizHawk input log .txt
#pragma once
#include <string>
#include <vector>
#include "nes.h"
namespace tas {
bool isMovie(const std::string& ext);   // lower case, with dot
bool load(const std::vector<uint8_t>& d, const std::string& ext, nes::Movie& m, bool& exact, std::string& err);  // exact: made by FlipNES, play with offset 0
std::vector<uint8_t> save(const nes::Movie& m, const std::string& ext, bool native = true);   // empty: unknown format
}
