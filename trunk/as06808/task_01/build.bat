@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake not found in PATH.
    goto :fail
)

echo [1/3] Configure...
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto :fail

echo [2/3] Build...
cmake --build build --config Release --parallel
if errorlevel 1 goto :fail

echo [3/3] Run...
set "APP=build\src\Release\as06808_task01_app.exe"
if not exist "%APP%" set "APP=build\src\as06808_task01_app.exe"
if not exist "%APP%" (
    echo [ERROR] Executable not found.
    goto :fail
)
"%APP%"

echo.
pause
exit /b 0

:fail
echo.
echo FAILED: see messages above.
pause
exit /b 1
