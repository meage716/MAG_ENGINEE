@echo off
setlocal EnableExtensions DisableDelayedExpansion
REM Her derleme once butun ders testlerini Debug ve Release olarak calistirir.
set "MagMode=debug"
set "MagRun=1"
set "MagTarget=mag_game"
set "MagExampleFlag="
set "MagCheckOnly=0"
REM Rastgele oynayan botlar: her derlemede kisa kosu; --bots N ile N deneme x 60 sn.
set "MagBots=32"
set "MagBotSteps=1800"
set "MagTestArgs="

:arguments
if /i "%~1"=="--quick" (
    set "MagTestArgs=%MagTestArgs% --quick"
    goto next_argument
)
if /i "%~1"=="--fast" (
    set "MagTestArgs=%MagTestArgs% --fast"
    goto next_argument
)
if /i "%~1"=="--jobs" (
    set "MagTestArgs=%MagTestArgs% --jobs %~2"
    shift /1
    goto next_argument
)
if /i "%~1"=="--check-only" (
    set "MagCheckOnly=1"
    goto next_argument
)
if /i "%~1"=="--bots" (
    set "MagBots=%~2"
    set "MagBotSteps=3600"
    shift /1
    goto next_argument
)
if "%~1"=="" goto prepare
if /i "%~1"=="debug" (
    set "MagMode=debug"
    goto next_argument
)
if /i "%~1"=="release" (
    set "MagMode=release"
    goto next_argument
)
if /i "%~1"=="--no-run" (
    set "MagRun=0"
    goto next_argument
)
REM cmd.exe tirnaksiz '=' isaretini de parametre ayirici kabul eder.
if /i "%~1"=="--example" (
    if /i "%~2"=="editor" (
        set "MagTarget=mag_editor_demo"
        set "MagExampleFlag=/DMAG_EXAMPLE_EDITOR"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="gameplay" (
        set "MagTarget=mag_gameplay"
        set "MagExampleFlag=/DMAG_EXAMPLE_GAMEPLAY"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="interface" (
        set "MagTarget=mag_interface"
        set "MagExampleFlag=/DMAG_EXAMPLE_INTERFACE"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="media" (
        set "MagTarget=mag_media"
        set "MagExampleFlag=/DMAG_EXAMPLE_MEDIA"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="narrative" (
        set "MagTarget=mag_narrative"
        set "MagExampleFlag=/DMAG_EXAMPLE_NARRATIVE"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="language" (
        set "MagTarget=mag_language"
        set "MagExampleFlag=/DMAG_EXAMPLE_LANGUAGE"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="ready" (
        set "MagTarget=mag_ready"
        set "MagExampleFlag=/DMAG_EXAMPLE_READY"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="collector" (
        set "MagTarget=mag_collector"
        set "MagExampleFlag=/DMAG_EXAMPLE_COLLECTOR"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="movement" (
        set "MagTarget=mag_movement"
        set "MagExampleFlag=/DMAG_EXAMPLE_MOVEMENT"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="script" (
        set "MagTarget=mag_script"
        set "MagExampleFlag=/DMAG_EXAMPLE_SCRIPT"
        shift /1
        goto next_argument
    )
    if /i "%~2"=="story" (
        set "MagTarget=mag_story"
        set "MagExampleFlag=/DMAG_EXAMPLE_STORY"
        shift /1
        goto next_argument
    )
    echo [HATA] Ornek adi ready, script, movement, story, collector, language, narrative, media interface, gameplay veya editor olmali.
    exit /b 2
)
if /i "%~1"=="--example=language" (
    set "MagTarget=mag_language"
    set "MagExampleFlag=/DMAG_EXAMPLE_LANGUAGE"
    goto next_argument
)
if /i "%~1"=="--example=ready" (
    set "MagTarget=mag_ready"
    set "MagExampleFlag=/DMAG_EXAMPLE_READY"
    goto next_argument
)
if /i "%~1"=="--example=movement" (
    set "MagTarget=mag_movement"
    set "MagExampleFlag=/DMAG_EXAMPLE_MOVEMENT"
    goto next_argument
)
if /i "%~1"=="--example=collector" (
    set "MagTarget=mag_collector"
    set "MagExampleFlag=/DMAG_EXAMPLE_COLLECTOR"
    goto next_argument
)
if /i "%~1"=="--example=story" (
    set "MagTarget=mag_story"
    set "MagExampleFlag=/DMAG_EXAMPLE_STORY"
    goto next_argument
)
echo [HATA] Bilinmeyen secenek: %~1
echo Kullanim: build.bat [debug^|release] [--no-run] [--check-only] [--bots N] [--quick] [--fast] [--jobs N]
echo Ornek secimi: --example ready/movement/story/collector/language/narrative/media/interface/gameplay
exit /b 2
:next_argument
REM /1 betigin kendi yolunu (yuzde-0) korur, yalniz secenekleri kaydirir.
shift /1
goto arguments

:prepare
REM Betik baska bir klasorden cagrilsa da proje kokunde calis.
pushd "%~dp0"
if errorlevel 1 exit /b 1
call tools\compiler.bat
if errorlevel 1 goto failed
for %%D in (build\debug build\release build_output) do (
    if not exist "%%D" mkdir "%%D"
    if errorlevel 1 goto failed
)
if not exist "tests\*_tests.c" (
    echo [HATA] Calistirilacak test bulunamadi.
    goto failed
)

echo [KATALOG] Imza, belge ve ornek uyumu
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\catalog.c /Fo:build\mag_catalog.obj /Fe:build\mag_catalog.exe /link /incremental:no
if errorlevel 1 goto failed
REM Calistirilan araclar "||" ile denetlenir: "if errorlevel 1" cokmeyi (eksi cikis kodu) basari sayar.
build\mag_catalog.exe --check || goto failed

echo [DIL] Betik kaynak kontrolu
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\language_check.c /Fo:build\language_check.obj /Fe:build\language_check.exe /link /incremental:no ole32.lib windowscodecs.lib
if errorlevel 1 goto failed
for /r data %%S in (*.magc) do (
    build\language_check.exe "%%S" || goto failed
)

echo [PROJE] Icerik ve baglanti kontrolu
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\project_check.c /Fo:build\project_check.obj /Fe:project_check.exe /link /incremental:no ole32.lib windowscodecs.lib
if errorlevel 1 goto failed
.\project_check.exe >build\project_report.txt 2>&1 || (
    type build\project_report.txt
    goto failed
)
if "%MagCheckOnly%"=="1" (
    type build\project_report.txt
    goto succeeded
)

for %%D in (build\debug build\release build_output) do (
    xcopy data "%%D\data\" /E /I /Y >nul
    if errorlevel 1 goto failed
)

REM Yeni paketlerin *_tests.c dosyalari otomatik katilir. Paralel (tools\test_run.c, 22.1): her test kendi gecici klasorunde,
REM Debug ve Release; --quick degismeyen testleri atlar, --fast ayrica her testi tek yapida (en hizlisi) kosar, --jobs N paralellik. Sureler: build\test_times.txt
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\test_run.c /Fo:build\test_run.obj /Fe:build\test_run.exe /link /incremental:no
if errorlevel 1 goto failed
.\build\test_run.exe %MagTestArgs% || goto failed

call .\story_check.bat >build\story_report.txt 2>&1 || (
    type build\story_report.txt
    goto failed
)

echo [PROVA] Cizimli ve ekransiz simulasyon karsilastirmasi
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\simulation_probe.c /Fo:build\simulation_probe.obj /Fe:build_output\simulation_probe.exe /link /incremental:no ole32.lib windowscodecs.lib
if errorlevel 1 goto failed
build_output\simulation_probe.exe >build\simulation_report.txt 2>&1 || (
    type build\simulation_report.txt
    goto failed
)
type build\simulation_report.txt

REM Ikiye bolerek arama araci (yalniz derlenir): build_output\bisect.exe --commits IYI / --content
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\bisect.c /Fo:build\bisect.obj /Fe:build_output\bisect.exe /link /incremental:no
if errorlevel 1 goto failed

echo [BOT] Rastgele oynayan botlar: %MagBots% deneme x %MagBotSteps% adim
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\bot_run.c /Fo:build\bot_run.obj /Fe:build_output\bot_run.exe /link /incremental:no ole32.lib windowscodecs.lib
if errorlevel 1 goto failed
.\build_output\bot_run.exe --trials %MagBots% --steps %MagBotSteps% || (
    echo [HATA] Bot bulgusu: build\bot_report.txt - her biri "build_output\bot_run.exe --replay TOHUM" ile yeniden oynatilir.
    goto failed
)

set "MagGameFlags=/Od"
if /i "%MagMode%"=="release" set "MagGameFlags=/O2 /DNDEBUG"
echo [OYUN] %MagTarget% / %MagMode%
cl /nologo /std:c17 /utf-8 /W4 /WX /Z7 %MagGameFlags% %MagExampleFlag% src\mag_build.c /Fo:build\%MagMode%\%MagTarget%.obj /Fe:build\%MagMode%\%MagTarget%.exe /link /incremental:no /debug /opt:ref /opt:icf /pdbaltpath:%%_PDB%% user32.lib gdi32.lib ole32.lib windowscodecs.lib
if errorlevel 1 goto failed
REM Yalniz basarili testlerden ve derlemeden sonra oyun ciktisini yenile.
copy /Y "build\%MagMode%\%MagTarget%.exe" "build_output\%MagTarget%.exe" >nul
if errorlevel 1 goto failed
REM Oynatici (27.2): .magc ile yazilan projeler icin hazir exe; derleyici gerekmez.
call tools\player.bat
if errorlevel 1 goto failed
copy /Y "build\%MagMode%\%MagTarget%.pdb" "build_output\%MagTarget%.pdb" >nul
echo [BASARILI] Butun testler gecti. Oyun: %~dp0build_output\%MagTarget%.exe
if "%MagRun%"=="0" goto succeeded
echo [KONTROL] ESC: kapat. Orneklerde WASD: hareket.
"build_output\%MagTarget%.exe" || goto game_failed
:succeeded
popd
exit /b 0

:failed
echo [HATA] Derleme durdu; oyun baslatilmadi. Yukaridaki hatayi okuyun.
popd
exit /b 1
:game_failed
echo [HATA] Oyun hata koduyla kapandi.
popd
exit /b 1


