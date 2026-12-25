@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"
set "PYTHONUTF8=1"
if exist "D:\anaconda\python.exe" set "PATH=D:\anaconda;%PATH%"
where python >nul 2>&1
if errorlevel 1 (
    echo Python 3.10+ is required.
    pause
    exit /b 1
)
python review.py --prompt --publish-only
set "result=%errorlevel%"
pause
exit /b %result%
