@echo off
setlocal
cd /d "%~dp0..\Run\APPCFDPost\bin" || exit /b 1
set "QT_PLUGIN_PATH="
set "QT_QPA_PLATFORM_PLUGIN_PATH="
set "PYTHONHOME="
set "PYTHONPATH="
set "PATH=%CD%;%PATH%"
if /i "%~1"=="--check" exit /b 0
if /i "%~1"=="--wait" (
  start "" /wait "CFDPostAPP.exe"
  exit /b
)
start "" "CFDPostAPP.exe"
