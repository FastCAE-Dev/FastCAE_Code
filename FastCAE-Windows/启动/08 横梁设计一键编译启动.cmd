@echo off
setlocal
cd /d "%~dp0.." || exit /b 1
set "PY=D:\anaconda\python.exe"
if not exist "%PY%" set "PY=python"
"%PY%" -X utf8 -u "%~dp0..\beam_dev.py" %*
if not errorlevel 1 exit /b 0
echo.
echo Build or launch failed. See build\beam-dev\latest.log
if "%~1"=="" pause
exit /b 1
