@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake not found in PATH.
    goto :fail
)

echo [1/4] Configure...
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto :fail

echo [2/4] Build...
cmake --build build --config Release --parallel
if errorlevel 1 goto :fail

set "APP=build\src\Release\as06808_task01_app.exe"
if not exist "%APP%" set "APP=build\src\as06808_task01_app.exe"
if not exist "%APP%" (
    echo [ERROR] Executable not found.
    goto :fail
)

echo [3/4] Demo scenarios...
"%APP%" --demo
if errorlevel 1 goto :fail

echo [4/4] Plots...
where python >nul 2>nul
if errorlevel 1 (
    echo [i] Python not found, plots skipped.
) else (
    python tools\plot_results.py
)

echo.
echo Opening figures...
for %%F in ("doc\figures\*.png") do start "" "%%~fF"

echo.
echo Done. Figures: doc\figures
pause
exit /b 0

:fail
echo.
echo FAILED: see messages above.
pause
exit /b 1
