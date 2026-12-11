@echo off
rem Build the Blast Doors 1.1b reconstruction (32-bit) with the VS Build Tools (found by ..\vcenv.bat).
rem   build.bat           -> build\Blast.exe           (with the WIN11: changes; windowed by default)
rem   build.bat original  -> build\original\Blast.exe  (BD_ORIGINAL: original defaults, full-screen)
rem   set BD_COMPILE_ONLY=1 first to only compile the sources (no resources, no link; used by CI)
rem It also makes a play folder next to the exe, with the game data from ..\original\1.1b.
setlocal
cd /d "%~dp0"
call "..\vcenv.bat" || exit /b 1
set OUT=build
set DEFS=
if /i "%1"=="original" (
    set OUT=build\original
    set DEFS=/DBD_ORIGINAL
)
if not exist %OUT% mkdir %OUT%

if defined BD_COMPILE_ONLY goto compile

rc /nologo /fo %OUT%\blast.res src\blast.rc || exit /b 1

cl /nologo /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS %DEFS% /Fo%OUT%\ /Fe%OUT%\Blast.exe ^
   src\blast.cpp src\palette.cpp src\surface.cpp src\main.cpp src\sound.cpp src\music.cpp src\crt.cpp src\present.cpp src\pen.cpp src\title.cpp src\pixbutton.cpp src\entry.cpp src\battle.cpp src\panel.cpp src\gamedata.cpp src\player.cpp src\store.cpp src\terrain.cpp src\view.cpp src\infopanel.cpp src\game.cpp src\world.cpp src\text.cpp src\clock.cpp src\input.cpp src\shot.cpp src\results.cpp src\options.cpp ^
   %OUT%\blast.res ^
   /link /SUBSYSTEM:WINDOWS ddraw.lib dsound.lib winmm.lib comdlg32.lib user32.lib gdi32.lib || exit /b 1

echo Built %OUT%\Blast.exe
call "..\mkplay.bat" 1.1b "%OUT%"
exit /b %errorlevel%

:compile
cl /nologo /c /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS %DEFS% /Fo%OUT%\ ^
   src\blast.cpp src\palette.cpp src\surface.cpp src\main.cpp src\sound.cpp src\music.cpp src\crt.cpp src\present.cpp src\pen.cpp src\title.cpp src\pixbutton.cpp src\entry.cpp src\battle.cpp src\panel.cpp src\gamedata.cpp src\player.cpp src\store.cpp src\terrain.cpp src\view.cpp src\infopanel.cpp src\game.cpp src\world.cpp src\text.cpp src\clock.cpp src\input.cpp src\shot.cpp src\results.cpp src\options.cpp || exit /b 1
echo Compiled all sources (compile-only check: no resources, nothing linked)
exit /b 0
