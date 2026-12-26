@echo off
setlocal
pushd "%~dp0" || exit /b 1
where gcc.exe >nul 2>nul
if errorlevel 1 (
    echo GCC was not found. Open a terminal with MinGW-w64 GCC on PATH.
    popd
    exit /b 1
)
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 src\main.c src\cube.c src\game.c src\render.c -o cube.exe -mwindows -lopengl32 -lgdi32 -luser32
if errorlevel 1 (
    popd
    exit /b 1
)
echo Built cube.exe
popd
exit /b 0
