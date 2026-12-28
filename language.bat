@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0"
call tools\compiler.bat
if errorlevel 1 goto failed
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\language_check.c /Fo:build\language_check.obj /Fe:build\language_check.exe /link /incremental:no ole32.lib windowscodecs.lib
if errorlevel 1 goto failed
if "%~1"=="" (build\language_check.exe data\language_demo.magc) else (build\language_check.exe %*)
set "MagLanguageResult=%errorlevel%"
popd
exit /b %MagLanguageResult%
:failed
popd
exit /b 1
