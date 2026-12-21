@echo off
setlocal
cd /d "%~dp0AppFlowPHengLEI"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "PATH=C:\Qt\Qt5.14.2\5.14.2\msvc2017_64\bin;%PATH%"
D:\anaconda\python.exe ..\ph.py > ..\ph.log 2>&1
