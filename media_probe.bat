@echo off
setlocal
cd /d "%~dp0"
call tools\compiler.bat
if errorlevel 1 exit /b 1
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\media_probe.c /Fo:build\media_probe.obj /Fe:media_probe.exe /link /incremental:no ole32.lib windowscodecs.lib
if errorlevel 1 exit /b 1
media_probe.exe %*
exit /b %errorlevel%
