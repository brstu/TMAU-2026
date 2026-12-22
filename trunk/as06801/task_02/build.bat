@echo off
setlocal
cd /d "%~dp0"

echo ==================================================
echo  Lab 2: build with CMake
echo ==================================================

echo.
echo [1/2] Configure project (cmake)...
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto error

echo.
echo [2/2] Build (cmake --build)...
cmake --build build --config Release
if errorlevel 1 goto error

echo.
echo ==================================================
echo  Run program (interactive)
echo ==================================================
if exist build\bin\sim_task_02.exe (set EXE=build\bin\sim_task_02.exe) else (set EXE=build\bin\Release\sim_task_02.exe)
"%EXE%"
if errorlevel 1 goto error

echo.
echo Done. Plots are shown right after the simulation.
pause
exit /b 0

:error
echo.
echo ERROR: build or run failed.
pause
exit /b 1
