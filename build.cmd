@echo off
setlocal
cd /d "%~dp0"
if not defined VSCMD_VER call :env
rc /nologo app.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /O2 /MT /EHsc /W4 /DUNICODE /D_UNICODE main.cpp share.cpp app.res user32.lib gdi32.lib d2d1.lib dwrite.lib shell32.lib windowsapp.lib iphlpapi.lib powrprof.lib /Fe:Charms.exe /link /SUBSYSTEM:WINDOWS
exit /b %errorlevel%
:env
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat"
exit /b
