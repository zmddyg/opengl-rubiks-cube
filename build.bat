@echo off
setlocal
pushd "%~dp0" || exit /b 1
where gcc.exe >nul 2>nul
if errorlevel 1 (
    echo GCC was not found. Open a terminal with MinGW-w64 GCC on PATH.
    goto failed
)
if not "%~2"=="" goto usage
if /i "%~1"=="test" goto test
if not "%~1"=="" goto usage

gcc -std=c11 -Wall -Wextra -Wpedantic -O2 src\main.c src\cube.c src\game.c src\solver.c src\render.c -o cube.exe -mwindows -lopengl32 -lgdi32 -luser32
if errorlevel 1 goto failed
echo Built cube.exe
goto done

:test
gcc -std=c11 -Wall -Wextra -Wpedantic -Isrc src\cube.c tests\test_cube.c -o test_cube.exe
if errorlevel 1 goto failed
.\test_cube.exe
if errorlevel 1 goto failed
gcc -std=c11 -Wall -Wextra -Wpedantic -Isrc src\cube.c src\game.c src\solver.c tests\test_game.c -o test_game.exe
if errorlevel 1 goto failed
.\test_game.exe
if errorlevel 1 goto failed
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Isrc src\cube.c src\solver.c tests\test_solver.c -o test_solver.exe
if errorlevel 1 goto failed
.\test_solver.exe
if errorlevel 1 goto failed
goto done

:usage
echo Usage: build.bat [test]
goto failed

:done
popd
exit /b 0

:failed
popd
exit /b 1
