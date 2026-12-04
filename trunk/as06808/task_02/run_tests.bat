@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

echo ============================================================
echo  TMAU, lab 02: build, Google Test, coverage
echo ============================================================

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake not found in PATH.
    echo Install it from https://cmake.org/download/ and enable
    echo "Add CMake to the system PATH" during setup.
    echo Russian guide: trunk\as06808\SETUP_AND_RUN.md
    goto :fail
)

REM --- Clean build to get honest coverage numbers ---
if exist build rmdir /s /q build
if exist build (
    echo [!] build folder is locked, moving it aside...
    move build "%TEMP%\task02_build_%RANDOM%" >nul 2>&1
)

REM --- Coverage is measured only in the opt-in GCC build ---
REM     run_tests.bat           -> default generator (Visual Studio), saved report
REM     run_tests.bat --coverage -> MinGW + gcovr, live numbers
set "MEASURE=OFF"
set "COVERAGE=OFF"
if /I "%~1"=="--coverage" set "MEASURE=ON"

if /I "%MEASURE%"=="ON" (
    where g++ >nul 2>nul
    if errorlevel 1 (
        echo [i] g++ not found in PATH, live coverage is impossible.
        set "MEASURE=OFF"
    ) else (
        where mingw32-make >nul 2>nul
        if errorlevel 1 (
            echo [i] mingw32-make not found in PATH, live coverage is impossible.
            set "MEASURE=OFF"
        )
    )
)

echo.
echo [1/4] Configuring the project...
if /I "%MEASURE%"=="ON" (
    cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
    if errorlevel 1 goto :configure_failed
    set "COVERAGE=ON"
    goto :build
)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=OFF
if errorlevel 1 goto :fail
goto :build

:configure_failed
echo.
echo [i] MinGW configure failed (usually the Google Test download).
echo [i] Falling back to the default CMake generator without coverage.
if exist build rmdir /s /q build
set "COVERAGE=OFF"
set "MEASURE=OFF"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=OFF
if errorlevel 1 goto :fail

:build
echo.
echo [2/4] Building...
cmake --build build --config Debug --parallel
if errorlevel 1 goto :fail

echo.
echo [3/4] Running Google Test...
pushd build
ctest -C Debug --output-on-failure --output-junit test_report.xml > test_report.txt 2>&1
set "TEST_RC=%ERRORLEVEL%"
type test_report.txt
popd
if not "%TEST_RC%"=="0" goto :fail

echo.
echo [4/4] Coverage report...
if /I "%COVERAGE%"=="ON" (
    call :coverage
) else (
    call :show_saved
)

echo.
echo ============================================================
echo  SUCCESS: all tests passed
echo  Reports: build\test_report.txt, build\test_report.xml
echo ============================================================

echo.
echo [5/5] Launching the application...
set "APP=build\src\Debug\as06808_task02_app.exe"
if not exist "%APP%" set "APP=build\src\as06808_task02_app.exe"
if not exist "%APP%" (
    echo [i] Application not found, skipping launch.
) else (
    "%APP%"
)

echo.
pause
exit /b 0

:coverage
cd /d "%~dp0"
where gcovr >nul 2>nul
if errorlevel 1 python -m pip install --user gcovr >nul 2>&1

set "GCOVR=gcovr"
where gcovr >nul 2>nul
if errorlevel 1 set "GCOVR=python -m gcovr"

%GCOVR% -r . --filter "src/.*" --exclude ".*_deps.*" --exclude ".*main\.cpp" ^
        --print-summary --txt build\coverage_report.txt --xml build\coverage.xml ^
        --html-details build\coverage.html
if not exist build\coverage_report.txt goto :show_saved

set "COV_LINES="
for /f "tokens=2" %%A in ('findstr /c:"TOTAL" build\coverage_report.txt') do set "COV_LINES=%%A"
if "%COV_LINES%"=="0" goto :show_saved

type build\coverage_report.txt
exit /b 0

:show_saved
cd /d "%~dp0"
echo [i] Live gcov data is unavailable: this build has no GCC instrumentation.
echo     Run "run_tests.bat --coverage" (MinGW + gcovr) to measure it live.
if exist "doc\coverage\coverage_report.txt" (
    echo [i] Saved coverage report from the GCC build:
    type "doc\coverage\coverage_report.txt"
) else (
    echo [i] Saved report not found.
)
exit /b 0

:fail
echo.
echo ============================================================
echo  FAILED: see messages above
echo  Russian guide: trunk\as06808\SETUP_AND_RUN.md
echo ============================================================
exit /b 1
