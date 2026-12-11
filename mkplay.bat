@echo off
rem Make a folder you can play in: the game data of one original release plus a built exe.
rem   mkplay.bat <version in original\> <folder holding Blast.exe>
rem The build.bat scripts call this. Saves and settings already in the play folder are kept.
setlocal
set "DATA=%~dp0original\%~1"
set "PLAY=%~f2\play"
if not exist "%DATA%\" (echo No game data in %DATA% & exit /b 1)
robocopy "%DATA%" "%PLAY%" /E /XF Blast.exe /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 (echo Could not copy the game data to %PLAY% & exit /b 1)
copy /y "%~f2\Blast.exe" "%PLAY%\Blast.exe" >nul || (echo Could not copy to %PLAY%: is the game running? & exit /b 1)
echo Ready to play: %PLAY%\Blast.exe
exit /b 0
