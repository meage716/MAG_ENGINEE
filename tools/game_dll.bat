@echo off
setlocal
REM Editor icin oyun DLL'i: <proje>\src\game\main_game.c -> <proje>\build\game\mag_game.dll.
REM %1: proje koku (data\ ve src\game\ burada); verilmezse motor deposu. Motor fonksiyonlari
REM mag_editor.exe icinden gelir; once editor.bat calismis olmali (build\mag_editor.lib).
set "MagRoot=%~1"
pushd "%~dp0.."
if errorlevel 1 exit /b 1
if "%MagRoot%"=="" set "MagRoot=%CD%"
call tools\compiler.bat
if errorlevel 1 goto failed
if not exist build\mag_editor.lib (
    echo [HATA] build\mag_editor.lib yok: once editor.bat ile editoru derleyin.
    goto failed
)
if not exist build\mag_catalog.exe goto catalog
REM content.h project.mag'den; icerik degismediyse dosyaya dokunulmaz. Kod 2: eski arac --content bilmiyor.
:content
build\mag_catalog.exe --content "%MagRoot%"
if errorlevel 2 goto catalog
if not "%errorlevel%"=="0" goto failed
goto compile
:catalog
if defined MagCatalogBuilt goto failed
set "MagCatalogBuilt=1"
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\catalog.c /Fo:build\mag_catalog.obj /Fe:build\mag_catalog.exe /link /incremental:no
if errorlevel 1 goto failed
goto content
:compile
if not exist "%MagRoot%\build\game" mkdir "%MagRoot%\build\game"
cl /nologo /std:c17 /utf-8 /W4 /WX /wd4100 /wd4189 /Od /Z7 /LD /I src\engine "%MagRoot%\src\game\main_game.c" /Fo:"%MagRoot%\build\game\mag_game.obj" /Fe:"%MagRoot%\build\game\mag_game.dll" /link /incremental:no /debug /EXPORT:Start /EXPORT:Game build\mag_editor.lib
if errorlevel 1 goto failed
popd
exit /b 0
:failed
popd
exit /b 1
