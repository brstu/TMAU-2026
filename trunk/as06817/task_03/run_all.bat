@echo off
setlocal EnableExtensions EnableDelayedExpansion
chcp 65001 >nul
cd /d "%~dp0"

echo =====================================================
echo  Lab 3 (as06817, variant 17): build, tests, docs, run
echo =====================================================

if not exist build mkdir build

echo.
echo [1/5] Configuring and building the project...
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto :fail
cmake --build build --config Release --parallel
if errorlevel 1 goto :fail

echo.
echo [2/5] Running unit tests (ctest)...
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto :fail

echo.
echo [3/5] Generating Doxygen documentation...
call :prepare_doxygen
if errorlevel 1 goto :fail
"%DOXYGEN_EXE%" Doxyfile
if errorlevel 1 goto :fail

echo.
echo [4/5] Starting the PID simulation application...
if exist "build\src\Release\as06817_task03_app.exe" (
    "build\src\Release\as06817_task03_app.exe"
) else (
    echo [ERROR] as06817_task03_app.exe was not found.
    goto :fail
)

echo.
echo [5/5] Generating and opening the simulation plot...
if exist "results.csv" (
    set "PLOT_NO_OPEN=1"
    python src\plot.py
    set "PLOT_NO_OPEN="
    if errorlevel 1 (
        echo [WARNING] Plot generation failed. Check Python/Matplotlib.
    ) else (
        if exist "results_plot.png" (
            echo Opening results_plot.png...
            start "" "%~dp0results_plot.png"
        ) else (
            echo [WARNING] results_plot.png was not created.
        )
    )
) else (
    echo [WARNING] results.csv was not created, plot skipped.
)

echo.
echo [DONE] Build, tests, documentation, simulation and plot completed.
echo        Documentation: doc\html\index.html
echo        Simulation data: results.csv
echo        Plot: results_plot.png
pause
exit /b 0

:prepare_doxygen
rem Use Doxygen from PATH or from the standard installation directory.
set "DOXYGEN_EXE="
for %%D in (doxygen.exe) do if not defined DOXYGEN_EXE set "DOXYGEN_EXE=%%~$PATH:D"
if not defined DOXYGEN_EXE if exist "%ProgramFiles%\doxygen\bin\doxygen.exe" set "DOXYGEN_EXE=%ProgramFiles%\doxygen\bin\doxygen.exe"
if not defined DOXYGEN_EXE if exist "%ProgramFiles(x86)%\doxygen\bin\doxygen.exe" set "DOXYGEN_EXE=%ProgramFiles(x86)%\doxygen\bin\doxygen.exe"

rem Graphviz (dot.exe) is required for class diagrams.
set "GRAPHVIZ_FOUND="
for %%D in (dot.exe) do if not defined GRAPHVIZ_FOUND set "GRAPHVIZ_FOUND=%%~$PATH:D"
if not defined GRAPHVIZ_FOUND if exist "%ProgramFiles%\Graphviz\bin\dot.exe" set "GRAPHVIZ_FOUND=%ProgramFiles%\Graphviz\bin\dot.exe"

rem Portable tools downloaded by a previous run are also reused.
if not defined DOXYGEN_EXE if exist "build\tools\doxygen\doxygen.exe" set "DOXYGEN_EXE=%CD%\build\tools\doxygen\doxygen.exe"
if not defined GRAPHVIZ_FOUND for /d %%G in ("build\tools\graphviz\Graphviz-*") do if exist "%%~fG\bin\dot.exe" set "GRAPHVIZ_FOUND=%%~fG\bin\dot.exe"

if defined DOXYGEN_EXE if defined GRAPHVIZ_FOUND (
    for %%I in ("%GRAPHVIZ_FOUND%") do set "PATH=%%~dpI;!PATH!"
    exit /b 0
)

rem Portable fallback: download the tools into the ignored build directory.
echo   Doxygen/Graphviz not found in PATH, downloading portable copies...
if not exist "build\tools" mkdir "build\tools"

if not defined DOXYGEN_EXE (
    if not exist "build\tools\doxygen.zip" (
        powershell -NoProfile -ExecutionPolicy Bypass -Command ^
          "Invoke-WebRequest -UseBasicParsing 'https://www.doxygen.nl/files/doxygen-1.18.0.windows.x64.bin.zip' -OutFile 'build\tools\doxygen.zip'"
        if errorlevel 1 exit /b 1
    )
    if not exist "build\tools\doxygen\doxygen.exe" (
        powershell -NoProfile -ExecutionPolicy Bypass -Command ^
          "Expand-Archive -Force 'build\tools\doxygen.zip' 'build\tools\doxygen'"
        if errorlevel 1 exit /b 1
    )
    set "DOXYGEN_EXE=%CD%\build\tools\doxygen\doxygen.exe"
)

if not defined GRAPHVIZ_FOUND (
    if not exist "build\tools\graphviz.zip" (
        powershell -NoProfile -ExecutionPolicy Bypass -Command ^
          "Invoke-WebRequest -UseBasicParsing 'https://gitlab.com/api/v4/projects/4207231/packages/generic/graphviz-releases/16.1.2/windows_10_cmake_Release_Graphviz-16.1.2-win64.zip' -OutFile 'build\tools\graphviz.zip'"
        if errorlevel 1 exit /b 1
    )
    if not exist "build\tools\graphviz" (
        powershell -NoProfile -ExecutionPolicy Bypass -Command ^
          "Expand-Archive -Force 'build\tools\graphviz.zip' 'build\tools\graphviz'"
        if errorlevel 1 exit /b 1
    )
    for /d %%G in ("build\tools\graphviz\Graphviz-*") do set "PATH=%%~fG\bin;!PATH!"
)

set "PATH=%CD%\build\tools\doxygen;!PATH!"
exit /b 0

:fail
cd /d "%~dp0"
echo.
echo [ERROR] One of the steps failed.
pause
exit /b 1
