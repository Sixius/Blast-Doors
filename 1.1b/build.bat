@echo off
rem Build the Blast Doors 1.1b reconstruction (32-bit) with the VS Build Tools (found by ..\vcenv.bat).
rem   build.bat           -> build\Blast.exe           (with the WIN11: changes; windowed by default)
rem   build.bat original  -> build\original\Blast.exe  (BD_ORIGINAL: original defaults, full-screen)
rem   set BD_COMPILE_ONLY=1 first to only compile the sources (no resources, no link; used by CI)
rem Run it from the game folder: it loads BDbitmap\*.bmp from there.
setlocal
cd /d "%~dp0"
call "%~dp0..\vcenv.bat" || exit /b 1
set OUT=build
set DEFS=
if /i "%1"=="original" (
    set OUT=build\original
    set DEFS=/DBD_ORIGINAL
)
if not exist %OUT% mkdir %OUT%

if defined BD_COMPILE_ONLY goto compile
if not exist src\res\blastcolors.pal goto nores

rc /nologo /fo %OUT%\blast.res src\blast.rc || exit /b 1

cl /nologo /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS %DEFS% /Fo%OUT%\ /Fe%OUT%\Blast.exe ^
   src\blast.cpp src\palette.cpp src\surface.cpp src\main.cpp src\sound.cpp src\music.cpp src\crt.cpp src\present.cpp src\pen.cpp src\title.cpp src\pixbutton.cpp src\entry.cpp src\battle.cpp src\panel.cpp src\gamedata.cpp src\player.cpp src\store.cpp src\terrain.cpp src\view.cpp src\infopanel.cpp src\game.cpp src\world.cpp src\text.cpp src\clock.cpp src\input.cpp src\shot.cpp src\results.cpp src\options.cpp ^
   %OUT%\blast.res ^
   /link /SUBSYSTEM:WINDOWS ddraw.lib dsound.lib winmm.lib comdlg32.lib user32.lib gdi32.lib || exit /b 1

echo Built %OUT%\Blast.exe
exit /b 0

:compile
cl /nologo /c /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS %DEFS% /Fo%OUT%\ ^
   src\blast.cpp src\palette.cpp src\surface.cpp src\main.cpp src\sound.cpp src\music.cpp src\crt.cpp src\present.cpp src\pen.cpp src\title.cpp src\pixbutton.cpp src\entry.cpp src\battle.cpp src\panel.cpp src\gamedata.cpp src\player.cpp src\store.cpp src\terrain.cpp src\view.cpp src\infopanel.cpp src\game.cpp src\world.cpp src\text.cpp src\clock.cpp src\input.cpp src\shot.cpp src\results.cpp src\options.cpp || exit /b 1
echo Compiled all sources (compile-only check: no resources, nothing linked)
exit /b 0

:nores
echo src\res is missing. It holds the cursors, palette and tables of the original game, which
echo this repository does not include. Extract them from your own Blast.exe 1.1b:
echo   python -I tools\extract_rsrc.py ^<path^>\Blast.exe build\rsrc\res
echo then copy the files from build\rsrc\res to src\res (keep src\blast.rc as it is).
exit /b 1
