@echo off
rem Compile-only check of single source files: tools\cc.bat src\input.cpp [more...]
setlocal
cd /d "%~dp0.."
call "%~dp0..\..\vcenv.bat" || exit /b 1
if not exist build\cc mkdir build\cc
cl /nologo /c /O2 /MT /EHsc /W3 /GS- /D_CRT_SECURE_NO_WARNINGS /Fobuild\cc\ %*
