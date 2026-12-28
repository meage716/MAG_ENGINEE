@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
call tools\compiler.bat
if errorlevel 1 exit /b 1
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 /Z7 /DMAG_EDITOR src\editor\editor_build.c /Fo:build\mag_editor.obj /Fe:mag_editor.exe /link /incremental:no /debug /opt:ref /opt:icf /pdbaltpath:%%_PDB%% /subsystem:windows /DEF:src\engine\generated\mag_exports.def /IMPLIB:build\mag_editor.lib user32.lib gdi32.lib comdlg32.lib ole32.lib windowscodecs.lib
if errorlevel 1 exit /b 1
if /i "%~1"=="--no-run" exit /b 0
start "" mag_editor.exe
REM Editor acikken: paketleme ve "kendi penceresinde oyna" icin oynatici (yarim dakika; pencereyi kapatmak zarar vermez).
call tools\player.bat
exit /b 0
