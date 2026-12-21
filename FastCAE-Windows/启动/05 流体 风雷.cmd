@echo off
setlocal
cd /d "%~dp0..\Run\AppFlowPHengLEI\bin" || exit /b 1
set "QT_PLUGIN_PATH="
set "QT_QPA_PLATFORM_PLUGIN_PATH="
set "PYTHONHOME="
set "PYTHONPATH="
set "PATH=%CD%;%PATH%"
if /i "%~1"=="--check" exit /b 0
if /i "%~1"=="--wait" (
  start "" /wait "FlowApp.exe"
  exit /b
)
start "" "FlowApp.exe"
