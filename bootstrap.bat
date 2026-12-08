@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tooling\remake\invoke.ps1" bootstrap %*
exit /b %errorlevel%
