@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake not found.
    echo Install it from https://cmake.org/download/ and enable
    echo "Add CMake to the system PATH" during setup.
    echo Russian guide: trunk\as06808\SETUP_AND_RUN.md
    goto :fail
)

echo [1/4] Building...
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo.
    echo [ERROR] CMake configuration failed. C++ compiler is probably missing.
    echo Install Visual Studio Build Tools with the
    echo "Desktop development with C++" workload.
    echo Russian guide: trunk\as06808\SETUP_AND_RUN.md
    goto :fail
)
cmake --build build --config Release --parallel
if errorlevel 1 goto :fail

set "APP=build\src\Release\as06808_task01_app.exe"
if not exist "%APP%" set "APP=build\src\as06808_task01_app.exe"
if not exist "%APP%" (
    echo [ERROR] Executable not found.
    goto :fail
)

echo.
echo [2/4] Demo scenarios...
"%APP%" --demo
if errorlevel 1 goto :fail

echo.
echo [3/4] Building plots...
where python >nul 2>nul
if errorlevel 1 (
    echo [i] Python not found, plots skipped.
    echo     Install Python with "Add python.exe to PATH".
    goto :skip
)
python tools\plot_results.py

echo.
echo [4/4] Opening figures...
for %%F in ("doc\figures\*.png") do start "" "%%~fF"

:skip
echo.
echo Done. Figures are in doc\figures
pause
exit /b 0

:fail
echo.
echo Failed. Russian guide: trunk\as06808\SETUP_AND_RUN.md
pause
exit /b 1
