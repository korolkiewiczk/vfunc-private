@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tooling\remake\invoke.ps1" package --project "%~dp0." %*
exit /b %errorlevel%
