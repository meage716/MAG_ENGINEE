@echo off
call "%~dp0build.bat" --check-only --no-run
exit /b %errorlevel%
