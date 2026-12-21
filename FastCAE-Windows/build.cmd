@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "QT=C:\Qt\Qt5.14.2\5.14.2\msvc2017_64"
set "PATH=%QT%\bin;C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;C:\Program Files\CMake\bin;%PATH%"
set "TOOLS_DIR=%CD%\Tools"
set "APP=%~1"
if not defined APP exit /b 1
cmake -S "%APP%" -B "build\%APP%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT%" -DTOOLS_DIR:PATH="%TOOLS_DIR%" -DCMAKE_AUTOGEN_PARALLEL=3 -DCMAKE_CXX_FLAGS_RELEASE="/O2 /Ob2 /DNDEBUG /MD" -DCMAKE_POLICY_VERSION_MINIMUM=3.10 >"%APP%.config.log" 2>&1 || exit /b 2
if "%~2"=="config" exit /b 0
ninja -C "build\%APP%" -j %2 -k 0 >"%APP%.build.log" 2>&1
exit /b %errorlevel%
