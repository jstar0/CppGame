@echo off
setlocal
pushd "%~dp0"
where g++.exe >nul 2>nul
if not errorlevel 1 goto :mingw
where cmake >nul 2>nul || goto :needtools
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto :failed
cmake --build build --config Release --parallel 4
if errorlevel 1 goto :failed
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto :failed
if exist "build\Release\Game.exe" (
    copy /Y "build\Release\Game.exe" "Game.exe" >nul
) else (
    copy /Y "build\Game.exe" "Game.exe" >nul
)
goto :verify

:mingw
rem Legacy mingw32-make misreads absolute UTF-8 paths. Keep every compiler input relative.
if not exist "build\mingw\test-world\data" mkdir "build\mingw\test-world\data"
if not exist "build\mingw\test-world\data" goto :failed
copy /Y "data\*.json" "build\mingw\test-world\data\" >nul
if errorlevel 1 goto :failed
copy /Y "data\*.txt" "build\mingw\test-world\data\" >nul
if errorlevel 1 goto :failed
echo test>"build\mingw\test-world\.test-world"
pushd "build\mingw"
call :compile
if errorlevel 1 (
    popd
    goto :failed
)
popd
pushd "build\mingw\test-world"
..\GameTests.exe
if errorlevel 1 (
    popd
    goto :failed
)
popd
copy /Y "build\mingw\Game.exe" "Game.exe" >nul

:verify
if errorlevel 1 goto :failed
Game.exe --check
if errorlevel 1 goto :failed
echo Ready. Start Game.exe to play.
popd
exit /b 0
:needtools
echo Please install MinGW-w64 g++ or CMake and a C++17 compiler to build from source.
:failed
popd
exit /b 1

:compile
echo Compiling the game and tests with g++ ...
set "flags=-std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 -I../../src -isystem ../../vendor"
set "objects=game.o battle.o save.o catalog.o ui.o duel.o console.o screens.o editor.o app.o"
g++.exe %flags% -c ../../src/game.cpp ../../src/battle.cpp ../../src/save.cpp ../../src/catalog.cpp ../../src/ui.cpp ../../src/duel.cpp ../../src/console.cpp ../../src/screens.cpp ../../src/editor.cpp ../../src/app.cpp ../../src/main.cpp ../../tests/test.cpp
if errorlevel 1 exit /b 1
g++.exe -static %objects% main.o -o Game.exe
if errorlevel 1 exit /b 1
g++.exe -static %objects% test.o -o GameTests.exe
if errorlevel 1 exit /b 1
exit /b 0
