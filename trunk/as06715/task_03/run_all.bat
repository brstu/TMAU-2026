@echo off
setlocal EnableExtensions
chcp 65001 >nul
title Variant 21 — Task 03 (PID) — Full build

cd /d "%~dp0"
set "PROJECT_DIR=%CD%"
set "BUILD_DIR=%PROJECT_DIR%\build"

echo ============================================================
echo [STEP 1/5] CMake configuration
echo ============================================================
where cmake >nul 2>nul
if errorlevel 1 (
    echo ERROR: CMake not found in PATH.
    goto :err
)
cmake -S "%PROJECT_DIR%" -B "%BUILD_DIR%" -DBUILD_TESTING=ON
if errorlevel 1 goto :err

echo.
echo ============================================================
echo [STEP 2/5] Build
echo ============================================================
cmake --build "%BUILD_DIR%" --config Debug --parallel
if errorlevel 1 goto :err

echo.
echo ============================================================
echo [STEP 3/5] Google Test
echo ============================================================
ctest --test-dir "%BUILD_DIR%" -C Debug --output-on-failure
if errorlevel 1 goto :err

echo.
echo ============================================================
echo [STEP 4/5] Doxygen
echo ============================================================
where doxygen >nul 2>nul
if errorlevel 1 (
    echo WARNING: Doxygen not found in PATH. Skipping docs.
    echo Install: https://www.doxygen.nl/download.html
    goto :run
)
doxygen "%PROJECT_DIR%\Doxyfile" > "%PROJECT_DIR%\doc\doxygen.log" 2>&1
if errorlevel 1 (
    echo ERROR: Doxygen failed. See doc\doxygen.log
    goto :err
)
echo Doxygen HTML: %PROJECT_DIR%\doc\html\index.html

:run
echo.
echo ============================================================
echo [STEP 5/5] Run simulation (interactive)
echo ============================================================
if exist "%BUILD_DIR%\Debug\variant21.exe" (
    "%BUILD_DIR%\Debug\variant21.exe"
) else if exist "%BUILD_DIR%\variant21.exe" (
    "%BUILD_DIR%\variant21.exe"
) else (
    echo ERROR: variant21.exe not found.
    goto :err
)

echo.
echo ============================================================
echo ALL STEPS FINISHED SUCCESSFULLY
echo ============================================================
pause
exit /b 0

:err
echo.
echo ============================================================
echo ERROR: STEP FAILED
echo ============================================================
pause
exit /b 1