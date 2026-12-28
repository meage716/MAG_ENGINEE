@echo off
:compiler
REM Hazir bir x64 Visual Studio ortami varsa tekrar kurma.
if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    where cl >nul 2>nul
    if not errorlevel 1 exit /b 0
)
set "MagVsWhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%MagVsWhere%" goto compiler_missing
set "MagVsRoot="
REM En yeni kurulumdan baslar; vcvars64.bat'i eksik (yarim kalmis) kurulumu atlar.
for /f "usebackq delims=" %%V in (`"%MagVsWhere%" -all -sort -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    if not defined MagVsRoot if exist "%%V\VC\Auxiliary\Build\vcvars64.bat" set "MagVsRoot=%%V"
)
if not defined MagVsRoot goto compiler_missing
call "%MagVsRoot%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
exit /b 0
:compiler_missing
echo [HATA] Visual Studio C++ derleme araclari bulunamadi.
echo x64 Native Tools Command Prompt icinden yeniden deneyin.
exit /b 1
