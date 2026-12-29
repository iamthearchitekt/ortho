@echo off
setlocal
cd /d "%~dp0"
if not defined VSCMD_VER call "%ProgramFiles%\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
set "FLAGS=/nologo /std:c11 /O2 /volatile:ms /MT /Gy /utf-8 /wd4305 /wd4244 /wd4267"
rc /nologo app.rc || exit /b 1
cl %FLAGS% main.c app.res /Fe:ORTHO.exe /link /SUBSYSTEM:WINDOWS /OPT:REF user32.lib gdi32.lib comdlg32.lib gdiplus.lib shell32.lib kernel32.lib || exit /b 1
cl %FLAGS% check.c || exit /b 1
cl %FLAGS% integration.c /link /OPT:REF user32.lib gdi32.lib comdlg32.lib gdiplus.lib shell32.lib kernel32.lib || exit /b 1
check.exe && integration.exe

