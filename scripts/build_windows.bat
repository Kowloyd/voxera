@echo off
REM Visual Studio 2022 + CMake 3.22+
cd /d %~dp0\..
cmake -B build -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build build --config Release --parallel || exit /b 1
ctest --test-dir build -C Release --output-on-failure
