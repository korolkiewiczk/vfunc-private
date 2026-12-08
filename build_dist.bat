@echo off
call "%~dp0build.bat" %*
if errorlevel 1 exit /b %errorlevel%
call "%~dp0package.bat"
exit /b %errorlevel%
