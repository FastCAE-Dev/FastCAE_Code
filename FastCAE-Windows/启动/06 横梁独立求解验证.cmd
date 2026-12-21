@echo off
setlocal
cd /d "%~dp0..\Course" || exit /b 1
"D:\anaconda\python.exe" -E -s beam_probe.py
set "STATUS=%ERRORLEVEL%"
if /i not "%~1"=="--check" pause
exit /b %STATUS%
