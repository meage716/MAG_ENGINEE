@echo off
setlocal
cd /d "%~dp0"
call tools\compiler.bat
if errorlevel 1 exit /b 1
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\ui_probe.c /Fo:build\ui_probe.obj /Fe:ui_probe.exe /link /incremental:no ole32.lib windowscodecs.lib
if errorlevel 1 exit /b 1
ui_probe.exe
exit /b %errorlevel%
