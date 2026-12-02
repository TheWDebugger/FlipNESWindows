@echo off
REM Builds FlipNES.exe with CMake. Works from a "x64 Native Tools Command Prompt for VS" (MSVC) or with MinGW-w64 on the PATH.
where cl >nul 2>nul
if %errorlevel%==0 (
  cmake -S . -B build -A x64 || cmake -S . -B build
) else (
  cmake -S . -B build -G "MinGW Makefiles"
)
if errorlevel 1 exit /b 1
cmake --build build --config Release --target FlipNES
if errorlevel 1 exit /b 1
echo.
echo Done. Look for FlipNES.exe in build\Release or build.
