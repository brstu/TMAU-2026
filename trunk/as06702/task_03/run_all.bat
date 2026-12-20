@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"

echo ==========================================
echo [STEP 1/5] CMake configuration
echo ==========================================
cmake -S . -B build -DBUILD_TESTING=ON
if errorlevel 1 goto failed

echo.
echo ==========================================
echo [STEP 2/5] Build application and tests
echo ==========================================
cmake --build build --config Release
if errorlevel 1 goto failed

echo.
echo ==========================================
echo [STEP 3/5] Run Google Test
echo ==========================================
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto failed

echo.
echo ==========================================
echo [STEP 4/5] Generate Doxygen documentation
echo ==========================================
where doxygen >nul 2>nul
if errorlevel 1 (
    echo Doxygen not found. Trying automatic installation with winget...
    where winget >nul 2>nul
    if errorlevel 1 (
        echo ERROR: winget is not available.
        echo Install Doxygen manually: https://www.doxygen.nl/download.html
        goto failed
    )
    winget install --id Dimitri van Heesch.Doxygen -e --accept-package-agreements --accept-source-agreements
    if errorlevel 1 (
        echo ERROR: Doxygen installation failed.
        echo Install Doxygen manually: https://www.doxygen.nl/download.html
        goto failed
    )
    set "PATH=%PATH%;C:\Program Files\doxygen\bin"
)
where doxygen >nul 2>nul
if errorlevel 1 (
    echo Doxygen was installed but is not available in this terminal.
    echo Close this window, open a new terminal and run run_all.bat again.
    goto failed
)
doxygen Doxyfile
if errorlevel 1 goto failed

echo.
echo ==========================================
echo Starting TiMAY PID application...
echo ==========================================
if exist "build\src\Release\TiMAY_PID.exe" (
    "build\src\Release\TiMAY_PID.exe"
) else if exist "build\src\TiMAY_PID.exe" (
    "build\src\TiMAY_PID.exe"
) else (
    echo ERROR: TiMAY_PID.exe was not found.
    goto failed
)

echo.
echo ==========================================
echo [STEP 5/5] Generate simulation plot
echo ==========================================
if exist "results.csv" (
    where py >nul 2>nul
    if errorlevel 1 (
        echo Python launcher "py" not found. CSV was saved, plot skipped.
    ) else (
        py "%~dp0src\plot.py"
        if errorlevel 1 echo WARNING: Plot generation failed. Check Matplotlib installation.
    )
) else (
    echo No results.csv found. Plot generation skipped.
)

echo.
echo Application finished.
pause
exit /b 0

:failed
echo.
echo ERROR: An operation failed. Check the output above.
pause
exit /b 1
