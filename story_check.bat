@echo off
setlocal
cd /d "%~dp0"
call tools\compiler.bat
if errorlevel 1 exit /b 1
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\story_check.c /Fo:build\story_check.obj /Fe:story_check.exe /link /incremental:no ole32.lib windowscodecs.lib
if errorlevel 1 exit /b 1
.\story_check.exe %*
exit /b %errorlevel%
