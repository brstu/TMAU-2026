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
echo Building the plot for this run...
where python >nul 2>nul
if errorlevel 1 (
    echo [i] Python not found, plot skipped.
) else (
    python tools\plot_results.py >nul 2>&1
    if exist "doc\figures\result_run.png" start "" "doc\figures\result_run.png"
)

echo.
pause
exit /b 0

:fail
echo.
echo FAILED: see messages above.
pause
exit /b 1
