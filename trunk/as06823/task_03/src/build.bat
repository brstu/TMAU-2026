@echo off
chcp 65001 >nul
setlocal

title TMAU Task 03 - Build and Visualize

cd /d "%~dp0"

set "MSYS_BIN=D:\MSYS2\ucrt64\bin"
set "PATH=%MSYS_BIN%;%PATH%"

echo.
echo ==========================================
echo       TMAU TASK 03 - BUILD AND VISUALIZE
echo ==========================================
echo.

REM ==========================================
REM STEP 1. Проверка инструментов
REM ==========================================

echo [STEP 1/4] Checking tools...
echo.

if not exist "%MSYS_BIN%\g++.exe" (
    echo ERROR: GCC not found.
    pause
    exit /b 1
)

where python >nul 2>nul
if errorlevel 1 (
    echo ERROR: Python not found.
    pause
    exit /b 1
)

if not exist "plot_result.py" (
    echo ERROR: plot_result.py not found in src.
    pause
    exit /b 1
)

python -c "import matplotlib" >nul 2>nul
if errorlevel 1 (
    echo ERROR: Matplotlib not installed.
    echo Install with: python -m pip install matplotlib
    pause
    exit /b 1
)

echo All tools found.

REM ==========================================
REM STEP 2. Компиляция программы
REM ==========================================

echo.
echo [STEP 2/4] Compiling application...
echo.

g++ -std=c++17 -Wall -Wextra -Wpedantic ^
    main.cpp ^
    -o as06823_task_03.exe

if errorlevel 1 (
    echo.
    echo BUILD FAILED!
    pause
    exit /b 1
)

echo.
echo BUILD SUCCESSFUL.

REM ==========================================
REM STEP 3. Запуск симуляции
REM ==========================================

echo.
echo [STEP 3/4] Running simulation...
echo.

as06823_task_03.exe

if errorlevel 1 (
    echo.
    echo ERROR: Application execution failed.
    pause
    exit /b 1
)

REM ==========================================
REM STEP 4. Построение графиков
REM ==========================================

echo.
echo [STEP 4/4] Generating and displaying graphs...
echo.

python plot_result.py

if errorlevel 1 (
    echo.
    echo ERROR: Graph generation failed.
    pause
    exit /b 1
)

echo.
echo ==========================================
echo       BUILD AND VISUALIZATION COMPLETED
echo ==========================================
echo.
echo Graphs saved in:
echo ..\doc\img\
echo.

explorer "..\doc\img"

pause
exit /b 0