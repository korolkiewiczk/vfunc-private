@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tooling\remake\invoke.ps1" run --project "%~dp0." --target windows %*
exit /b %errorlevel%
