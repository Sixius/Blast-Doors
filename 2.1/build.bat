@echo off
rem Build the Blast Doors 2.1 fan patch (32-bit Windows exe).
rem   build.bat           -> build\Blast.exe, and build\play with the game data added
rem                          (2.1 uses 2.04's, from ..\original\2.04)
rem   set BD_OUT=build\x first to build only the exe, into another folder
rem   set BD_COMPILE_ONLY=1 first to only compile the sources (no resources, no link; used by CI)
rem For the unpatched game, build ..\2.04 instead (build.bat original there gives the
rem original full-screen behaviour).
rem ..\tools\make_release.py packs the download for players.
rem The sources are listed in the original exe's module order (static initialisers run in
rem link order, and the game depends on that); fan.cpp is new and goes last.
setlocal
cd /d "%~dp0"
call "..\vcenv.bat" || exit /b 1
set OUT=build
if defined BD_OUT set OUT=%BD_OUT%
if not exist %OUT% mkdir %OUT%

if defined BD_COMPILE_ONLY goto compile

rc /nologo /fo %OUT%\blast.res src\blast.rc || exit /b 1

cl /nologo /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS /Fo%OUT%\ /Fe%OUT%\Blast.exe ^
   src\widget.cpp src\bignum.cpp src\file.cpp src\strutil.cpp src\shots.cpp src\fire.cpp src\shopping.cpp src\ai.cpp src\items.cpp src\tank.cpp src\weapons.cpp src\objects.cpp src\world.cpp src\round.cpp src\present.cpp src\effects.cpp src\render.cpp src\terrain.cpp src\music.cpp src\sound.cpp src\ddraw.cpp src\palette.cpp src\dialogs.cpp src\text.cpp src\entry.cpp src\results.cpp src\store.cpp src\title.cpp src\settings.cpp src\net.cpp src\panels.cpp src\battle.cpp src\blast.cpp src\fan.cpp src\crt.cpp ^
   %OUT%\blast.res ^
   /link /SUBSYSTEM:WINDOWS /MANIFEST:NO ddraw.lib dsound.lib winmm.lib ole32.lib user32.lib gdi32.lib || exit /b 1

echo Built %OUT%\Blast.exe

if /i not "%OUT%"=="build" exit /b 0

call "..\mkplay.bat" 2.04 "%OUT%" || exit /b 1
copy /y "How to play.txt" "%OUT%\play\How to play.txt" >nul

rem Also copy the exe into your own game folder, if there is one: %BD_GAME%, or else a folder named
rem "Blast Doors 2.1" next to the repository folder.
if not defined BD_GAME if exist "..\..\Blast Doors 2.1\" set "BD_GAME=..\..\Blast Doors 2.1"
if not defined BD_GAME exit /b 0
copy /y build\Blast.exe "%BD_GAME%\Blast.exe" >nul || (echo Could not copy to %BD_GAME%: is the game running? & exit /b 1)
copy /y "How to play.txt" "%BD_GAME%\How to play.txt" >nul
echo Copied to %BD_GAME%\Blast.exe
exit /b 0

:compile
cl /nologo /c /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS /Fo%OUT%\ ^
   src\widget.cpp src\bignum.cpp src\file.cpp src\strutil.cpp src\shots.cpp src\fire.cpp src\shopping.cpp src\ai.cpp src\items.cpp src\tank.cpp src\weapons.cpp src\objects.cpp src\world.cpp src\round.cpp src\present.cpp src\effects.cpp src\render.cpp src\terrain.cpp src\music.cpp src\sound.cpp src\ddraw.cpp src\palette.cpp src\dialogs.cpp src\text.cpp src\entry.cpp src\results.cpp src\store.cpp src\title.cpp src\settings.cpp src\net.cpp src\panels.cpp src\battle.cpp src\blast.cpp src\fan.cpp src\crt.cpp || exit /b 1
echo Compiled all sources (compile-only check: no resources, nothing linked)
exit /b 0
