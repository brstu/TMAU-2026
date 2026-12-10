@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

echo ============================================================
echo  TMAU, lab 03: build, tests, Doxygen, plots
echo ============================================================

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake not found in PATH.
    echo Install it from https://cmake.org/download/ and enable
    echo "Add CMake to the system PATH" during setup.
    echo Russian guide: trunk\as06808\SETUP_AND_RUN.md
    goto :fail
)

if exist build rmdir /s /q build
if exist build move build "%TEMP%\task03_build_%RANDOM%" >nul 2>&1

echo.
echo [1/7] Configuring...
set "COVERAGE=OFF"
where g++ >nul 2>nul
if not errorlevel 1 set "COVERAGE=ON"

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=%COVERAGE%
if errorlevel 1 goto :fail

echo.
echo [2/7] Building...
cmake --build build --config Debug --parallel
if errorlevel 1 goto :fail

echo.
echo [3/7] Running Google Test...
pushd build
ctest -C Debug --output-on-failure --output-junit test_report.xml > test_report.txt 2>&1
set "TEST_RC=%ERRORLEVEL%"
type test_report.txt
popd
if not "%TEST_RC%"=="0" goto :fail

echo.
echo [4/7] Generating Doxygen documentation...
where doxygen >nul 2>nul
if errorlevel 1 (
    echo [i] Doxygen not found in PATH, skipping HTML documentation.
) else (
    doxygen Doxyfile
    if errorlevel 1 goto :fail
    echo Documentation: doc\html\index.html
)

echo.
echo [5/7] Demo scenarios and plots...
set "APP=build\src\Debug\as06808_task03_app.exe"
if not exist "%APP%" set "APP=build\src\as06808_task03_app.exe"
if not exist "%APP%" (
    echo [i] Demo executable not found, skipping plots.
) else (
    "%APP%" --demo
    where python >nul 2>nul
    if errorlevel 1 (
        echo [i] Python not found, skipping plots.
    ) else (
        python tools\plot_results.py
    )
)

echo.
echo [6/7] Launching the application...
set "APP=build\src\Debug\as06808_task03_app.exe"
if not exist "%APP%" set "APP=build\src\as06808_task03_app.exe"
if not exist "%APP%" (
    echo [i] Application not found, skipping launch.
) else (
    "%APP%"
)

echo.
echo [7/7] Building and opening the interactive plot...
if not exist "result_control.csv" (
    echo [i] result_control.csv not found, plot skipped.
) else (
    where python >nul 2>nul
    if errorlevel 1 (
        echo [i] Python not found, plot skipped.
    ) else (
        python tools\plot_results.py --interactive
        if exist "doc\figures\interactive_result.png" (
            echo Opening doc\figures\interactive_result.png...
            start "" "%~dp0doc\figures\interactive_result.png"
        ) else (
            echo [i] Interactive plot was not created.
        )
    )
)

echo.
echo ============================================================
echo  SUCCESS
echo  Tests:   build\test_report.txt
echo  Docs:    doc\html\index.html
echo  Figures: doc\figures
echo ============================================================

echo.
pause
exit /b 0

:fail
echo.
echo ============================================================
echo  FAILED: see messages above
echo  Russian guide: trunk\as06808\SETUP_AND_RUN.md
echo ============================================================
exit /b 1
