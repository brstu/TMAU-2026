@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"

echo =======================================
echo [STEP 1/4] CONFIGURE AND BUILD
echo =======================================
cmake -S . -B build -DBUILD_TESTING=ON
if errorlevel 1 goto error
cmake --build build --config Release
if errorlevel 1 goto error

echo.
echo =======================================
echo [STEP 2/4] RUN UNIT TESTS
echo =======================================
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto error

echo.
echo =======================================
echo [STEP 3/4] GENERATE DOXYGEN DOCUMENTATION
echo =======================================
where doxygen >nul 2>nul
if errorlevel 1 (
    echo Doxygen is not installed. Documentation generation was skipped.
) else (
    if exist "Doxyfile" (
        doxygen Doxyfile
        if errorlevel 1 goto error
    ) else (
        echo Doxyfile not found. Documentation generation was skipped.
    )
)

echo.
echo =======================================
echo [STEP 4/4] RUN SIMULATOR
echo =======================================
if not exist "build\pid_simulator.exe" (
    echo ERROR: simulator executable was not created.
    goto error
)
"build\pid_simulator.exe"
if errorlevel 1 goto error

echo.
echo ALL STEPS COMPLETED.
echo Results: results_pid.csv and results_pid.png
pause
exit /b 0

:error
echo.
echo ERROR: A step failed. Read the messages above.
pause
exit /b 1