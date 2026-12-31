#!/bin/sh
# Cross-compile FlipNES.exe on Linux/macOS with MinGW-w64:  sudo apt install g++-mingw-w64-x86-64
set -e
CXX=${CXX:-x86_64-w64-mingw32-g++}
RC=${RC:-x86_64-w64-mingw32-windres}
mkdir -p build
$RC -I src/win src/win/flipnes.rc -O coff -o build/flipnes_res.o
$CXX -std=c++17 -O2 -DUNICODE -D_UNICODE -DNOMINMAX -DWIN32_LEAN_AND_MEAN -Isrc \
  src/nes_core.cpp src/lua_host.cpp src/asm6502.cpp src/win/main.cpp src/win/luawin.cpp src/win/tools.cpp src/win/video.cpp src/win/audio.cpp src/win/input.cpp src/win/util.cpp src/win/rewind.cpp src/win/wavconv.cpp src/win/animconv.cpp src/synth.cpp src/tasfile.cpp src/win/forge.cpp src/wav2studybox.cpp src/tapeprep.cpp src/nesanim_conv.cpp build/flipnes_res.o \
  -o build/FlipNES.exe -static -static-libgcc -static-libstdc++ -mwindows \
  -luser32 -lgdi32 -lcomctl32 -lcomdlg32 -lwinmm -lshell32
echo "built build/FlipNES.exe"
