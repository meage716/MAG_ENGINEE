@echo off
REM Oynatici: .magc ile yazilan oyunlarin hazir exe'si (build_output\mag_player.exe). Editorun "Oyunu paketle" ve
REM "Kendi penceresinde" dugmeleri bunu kullanir. editor.bat her aciliste, build.bat testlerden sonra cagirir.
cd /d "%~dp0.."
if not exist build\release mkdir build\release
if not exist build_output mkdir build_output
call tools\compiler.bat
if errorlevel 1 exit /b 1
echo [OYNATICI] mag_player / release
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 /Z7 /DNDEBUG /DMAG_PLAYER src\mag_build.c /Fo:build\release\mag_player.obj /Fe:build\release\mag_player.exe /link /incremental:no /debug /opt:ref /opt:icf /pdbaltpath:%%_PDB%% user32.lib gdi32.lib ole32.lib windowscodecs.lib
if errorlevel 1 exit /b 1
copy /Y "build\release\mag_player.exe" "build_output\mag_player.exe" >nul
if errorlevel 1 exit /b 1
REM Hata ayiklama bilgisi: cokme raporunda fonksiyon ve satir adlari (win32_crash.c) exe'nin yanindaki .pdb'den gelir.
copy /Y "build\release\mag_player.pdb" "build_output\mag_player.pdb" >nul
exit /b 0
