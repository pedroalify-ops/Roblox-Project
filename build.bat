@echo off
setlocal
cd /d "%~dp0"
if not defined XYZ_ZIG set "XYZ_ZIG=zig.exe"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0src\build.ps1" -Compiler "%XYZ_ZIG%" -Output "%~dp0bin\XyzRoblox.exe"
exit /b %ERRORLEVEL%

