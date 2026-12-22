@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"

echo ============================================================
echo   TMAU laboratory work No. 3 - PID controller
echo   Full local build, tests, plots and Doxygen documentation
echo ============================================================
echo.

rem ------------------------------------------------------------------
rem Step 1. Configure and build the project.
rem ------------------------------------------------------------------
echo ============================================================
echo   [STEP 1/5] Configuring and building the project
echo ============================================================
where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake was not found in PATH.
    goto :error
)

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo [ERROR] CMake configuration failed.
    goto :error
)

cmake --build build --config Release --parallel 4
if errorlevel 1 (
    echo [ERROR] Build failed.
    goto :error
)

set "EXE=build\bin\tmau_lr3.exe"
if not exist "%EXE%" set "EXE=build\bin\Release\tmau_lr3.exe"
if not exist "%EXE%" (
    echo [ERROR] Executable tmau_lr3 was not found after the build.
    goto :error
)
echo [OK] Executable: %EXE%
echo.

rem ------------------------------------------------------------------
rem Step 2. Run Google Test suites with console progress.
rem ------------------------------------------------------------------
echo ============================================================
echo   [STEP 2/5] Running Google Test suites
echo ============================================================
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 (
    echo [ERROR] Unit tests failed.
    goto :error
)
echo [OK] All tests passed.
echo.

rem ------------------------------------------------------------------
rem Step 3. Generate the report data (CSV files).
rem ------------------------------------------------------------------
echo ============================================================
echo   [STEP 3/5] Running the demonstration experiments
echo ============================================================
if not exist results mkdir results
rem The program is fully interactive; "2" selects the demonstration set
rem in the console menu, and the program exits after writing the CSV files.
echo 2| "%EXE%"
if errorlevel 1 (
    echo [ERROR] Demonstration experiments failed.
    goto :error
)
echo [OK] CSV files and demo_metrics.csv were written to results\.
echo.

rem ------------------------------------------------------------------
rem Step 4. Build the report figures with Python/Matplotlib.
rem ------------------------------------------------------------------
echo ============================================================
echo   [STEP 4/5] Building report figures
echo ============================================================
where python >nul 2>nul
if errorlevel 1 (
    echo [WARNING] Python was not found. Report figures were not rebuilt.
    echo           Install Python 3 with matplotlib and run:
    echo           python src\plot_results.py --report
) else (
    python src\plot_results.py --report --results-dir results --out-dir doc\images
    if errorlevel 1 (
        echo [WARNING] Matplotlib figure generation failed.
        echo           Check that matplotlib and numpy are installed.
    ) else (
        echo [OK] Report figures were written to doc\images\.
    )
)
echo.

rem ------------------------------------------------------------------
rem Step 5. Generate Doxygen HTML documentation.
rem ------------------------------------------------------------------
echo ============================================================
echo   [STEP 5/5] Generating Doxygen documentation
echo ============================================================
set "DOXYGEN="
where doxygen >nul 2>nul
if not errorlevel 1 (
    set "DOXYGEN=doxygen"
)

if not defined DOXYGEN (
    if exist ".tools\doxygen.exe" (
        set "DOXYGEN=.tools\doxygen.exe"
    )
)

if not defined DOXYGEN (
    echo [INFO] Doxygen was not found. Downloading the portable release...
    if not exist ".tools" mkdir ".tools"
    powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; $zip=Join-Path '.tools' 'doxygen.zip'; Invoke-WebRequest -Uri 'https://github.com/doxygen/doxygen/releases/download/Release_1_18_0/doxygen-1.18.0.windows.x64.bin.zip' -OutFile $zip; Expand-Archive -Path $zip -DestinationPath '.tools' -Force"
    if errorlevel 1 (
        echo [ERROR] Could not download Doxygen.
        goto :error
    )
    set "DOXYGEN=.tools\doxygen.exe"
)

"%DOXYGEN%" Doxyfile
if errorlevel 1 (
    echo [ERROR] Doxygen generation failed.
    goto :error
)

if not exist "doc\html\.nojekyll" type nul > "doc\html\.nojekyll"
echo [OK] Documentation: doc\html\index.html
echo.

echo ============================================================
echo   [DONE] Build, tests, plots and documentation completed.
echo ============================================================
echo   Executable:    %EXE%
echo   Test report:   build\Testing\Temporary\LastTest.log
echo   CSV results:   results\
echo   Plots:         doc\images\
echo   Doxygen HTML:  doc\html\index.html
echo ============================================================
if /I not "%~1"=="--no-pause" pause
exit /b 0

:error
echo.
echo ============================================================
echo   [FAILED] The pipeline stopped with an error.
echo ============================================================
if /I not "%~1"=="--no-pause" pause
exit /b 1
