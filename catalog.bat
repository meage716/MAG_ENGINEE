@echo off
setlocal
pushd "%~dp0"
call tools\compiler.bat
if errorlevel 1 exit /b 1
if not exist build mkdir build
cl /nologo /std:c17 /utf-8 /W4 /WX /O2 tools\catalog.c /Fo:build\mag_catalog.obj /Fe:build\mag_catalog.exe /link /incremental:no
if errorlevel 1 exit /b 1
if "%~1"=="" (build\mag_catalog.exe --write) else (build\mag_catalog.exe %*)
set "MagCatalogResult=%errorlevel%"
popd
exit /b %MagCatalogResult%
