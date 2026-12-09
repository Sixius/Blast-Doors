@echo off
rem Build the Blast Doors 2.04 reconstruction (32-bit) with the VS Build Tools (found by ..\vcenv.bat).
rem   build.bat           -> build\Blast.exe           (with the WIN11: changes; windowed by default)
rem   build.bat original  -> build\original\Blast.exe  (BD_ORIGINAL: original defaults, full-screen)
rem   set BD_OUT=build\x first to build into another folder
rem   set BD_COMPILE_ONLY=1 first to only compile the sources (no resources, no link; used by CI)
rem Run it from the game folder: it loads Art\*.bmp from there.
setlocal
cd /d "%~dp0"
call "%~dp0..\vcenv.bat" || exit /b 1
set OUT=build
set DEFS=
if /i "%1"=="original" (
    set OUT=build\original
    set DEFS=/DBD_ORIGINAL
)
if defined BD_OUT set OUT=%BD_OUT%
if not exist %OUT% mkdir %OUT%

if defined BD_COMPILE_ONLY goto compile
if not exist src\res\blastcolors.pal goto nores

rc /nologo /fo %OUT%\blast.res src\blast.rc || exit /b 1

cl /nologo /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS %DEFS% /Fo%OUT%\ /Fe%OUT%\Blast.exe ^
   src\widget.cpp src\bignum.cpp src\file.cpp src\strutil.cpp src\shots.cpp src\fire.cpp src\shopping.cpp src\ai.cpp src\items.cpp src\tank.cpp src\weapons.cpp src\objects.cpp src\world.cpp src\round.cpp src\present.cpp src\effects.cpp src\render.cpp src\terrain.cpp src\music.cpp src\sound.cpp src\ddraw.cpp src\palette.cpp src\dialogs.cpp src\text.cpp src\entry.cpp src\results.cpp src\store.cpp src\title.cpp src\settings.cpp src\net.cpp src\panels.cpp src\battle.cpp src\blast.cpp src\crt.cpp ^
   %OUT%\blast.res ^
   /link /SUBSYSTEM:WINDOWS ddraw.lib dsound.lib winmm.lib ole32.lib user32.lib gdi32.lib || exit /b 1

echo Built %OUT%\Blast.exe
exit /b 0

:compile
cl /nologo /c /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS %DEFS% /Fo%OUT%\ ^
   src\widget.cpp src\bignum.cpp src\file.cpp src\strutil.cpp src\shots.cpp src\fire.cpp src\shopping.cpp src\ai.cpp src\items.cpp src\tank.cpp src\weapons.cpp src\objects.cpp src\world.cpp src\round.cpp src\present.cpp src\effects.cpp src\render.cpp src\terrain.cpp src\music.cpp src\sound.cpp src\ddraw.cpp src\palette.cpp src\dialogs.cpp src\text.cpp src\entry.cpp src\results.cpp src\store.cpp src\title.cpp src\settings.cpp src\net.cpp src\panels.cpp src\battle.cpp src\blast.cpp src\crt.cpp || exit /b 1
echo Compiled all sources (compile-only check: no resources, nothing linked)
exit /b 0

:nores
echo src\res is missing. It holds the cursors, palette and tables of the original game, which
echo this repository does not include. Extract them from your own Blast.exe 2.04:
echo   python -I tools\extract_rsrc.py ^<path^>\Blast.exe build\rsrc\res
echo then copy the files from build\rsrc\res to src\res (keep src\blast.rc as it is).
exit /b 1
