@echo off
rem Build the Blast Doors 2.1 fan patch (32-bit Windows exe).
rem   build.bat           -> build\Blast.exe and build\BlastDoors-2.1.zip (the player download),
rem                          and a copy in your game folder (see the end of this file)
rem   set BD_OUT=build\x first to build only the exe, into another folder
rem   set BD_COMPILE_ONLY=1 first to only compile the sources (no resources, no link; used by CI)
rem For the unpatched game, build ..\2.04 instead (build.bat original there gives the
rem original full-screen behaviour).
rem Run the exe from a game folder: it loads Art\*.bmp etc. from there.
rem The sources are listed in the original exe's module order (static initialisers run in
rem link order, and the game depends on that); fan.cpp is new and goes last.
setlocal
cd /d "%~dp0"
call "..\vcenv.bat" || exit /b 1
set OUT=build
if defined BD_OUT set OUT=%BD_OUT%
if not exist %OUT% mkdir %OUT%

if defined BD_COMPILE_ONLY goto compile
if not exist src\res\blastcolors.pal goto nores

rc /nologo /fo %OUT%\blast.res src\blast.rc || exit /b 1

cl /nologo /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS /Fo%OUT%\ /Fe%OUT%\Blast.exe ^
   src\widget.cpp src\bignum.cpp src\file.cpp src\strutil.cpp src\shots.cpp src\fire.cpp src\shopping.cpp src\ai.cpp src\items.cpp src\tank.cpp src\weapons.cpp src\objects.cpp src\world.cpp src\round.cpp src\present.cpp src\effects.cpp src\render.cpp src\terrain.cpp src\music.cpp src\sound.cpp src\ddraw.cpp src\palette.cpp src\dialogs.cpp src\text.cpp src\entry.cpp src\results.cpp src\store.cpp src\title.cpp src\settings.cpp src\net.cpp src\panels.cpp src\battle.cpp src\blast.cpp src\fan.cpp src\crt.cpp ^
   %OUT%\blast.res ^
   /link /SUBSYSTEM:WINDOWS /MANIFEST:NO ddraw.lib dsound.lib winmm.lib ole32.lib user32.lib gdi32.lib || exit /b 1

echo Built %OUT%\Blast.exe

if /i not "%OUT%"=="build" exit /b 0

rem The download for players: the exe, the plain-text instructions and the licence.
powershell -NoProfile -Command "Compress-Archive -Force -Path 'build\Blast.exe','How to play.txt','..\LICENSE','..\NOTICE' -DestinationPath 'build\BlastDoors-2.1.zip'" || exit /b 1
echo Packed build\BlastDoors-2.1.zip

rem Copy the exe into a game folder, if there is one: %BD_GAME%, or else a folder named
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

:nores
echo src\res is missing. It holds the cursors, palette and tables of the original game, which
echo this repository does not include. Extract them from your own Blast.exe 2.04:
echo   python -I tools\extract_rsrc.py ^<path^>\Blast.exe build\rsrc\res
echo then copy the files from build\rsrc\res to src\res (keep src\blast.rc as it is).
exit /b 1
