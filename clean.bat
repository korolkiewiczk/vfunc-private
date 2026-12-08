@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tooling\remake\clean.ps1" -Project "%~dp0." %*
exit /b %errorlevel%
