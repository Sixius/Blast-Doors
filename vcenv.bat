@echo off
rem Set up the 32-bit MSVC environment for the build.bat scripts.
rem Order: an already set up x86 developer prompt, then %VCVARSALL%, then the newest
rem Visual Studio / Build Tools found by vswhere.
if /i "%VSCMD_ARG_TGT_ARCH%"=="x86" where cl >nul 2>nul && exit /b 0
if defined VCVARSALL if exist "%VCVARSALL%" goto run
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCVARSALL=%%i\VC\Auxiliary\Build\vcvarsall.bat"
)
if defined VCVARSALL if exist "%VCVARSALL%" goto run
echo No Visual C++ build tools found. Install the VS Build Tools (C++ workload) or set VCVARSALL.
exit /b 1
:run
call "%VCVARSALL%" x86 >nul
