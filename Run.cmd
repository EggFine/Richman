@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "preset=release"
if /i "%~1"=="debug" set "preset=debug"
cmake --preset %preset% --log-level=NOTICE || exit /b 1
cmake --build --preset %preset% --target Richman || exit /b 1
start "" "%~dp0out\build\%preset%\bin\Richman.exe"
