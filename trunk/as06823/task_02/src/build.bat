@echo off
chcp 65001 >nul
setlocal

title TMAU Task 02

cd /d "%~dp0"

set "MSYS_BIN=D:\MSYS2\ucrt64\bin"
set "PATH=%MSYS_BIN%;%PATH%"

echo ==========================================
echo          TMAU TASK 02 - BUILD
echo ==========================================
echo.

if not exist "%MSYS_BIN%\g++.exe" (
    echo ERROR: GCC not found!
    pause
    exit /b 1
)

echo [1/2] Compiling modules...
echo.

if not exist "main.cpp" (
    echo ERROR: main.cpp not found in src!
    echo.
    echo Available source files:
    dir /b *.cpp
    pause
    exit /b 1
)

g++ -std=c++17 -Wall -Wextra -Wpedantic *.cpp -o task02.exe

if errorlevel 1 (
    echo.
    echo BUILD FAILED!
    pause
    exit /b 1
)

echo.
echo [2/2] Running program...
echo.
echo ==========================================
echo.

task02.exe

echo.
echo ==========================================
echo             PROGRAM FINISHED
echo ==========================================
echo.

pause