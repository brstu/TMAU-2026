
@echo off
setlocal

cd /d "%~dp0"

set BUILD_DIR=build-mingw

echo TMAU-2026 / task_02
echo Build, run tests, measure coverage
echo.

echo [1/5] Configuring CMake...
cmake -S . -B %BUILD_DIR% -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
if errorlevel 1 goto :error
echo.

echo [2/5] Building project and tests...
cmake --build %BUILD_DIR%
if errorlevel 1 goto :error
echo.

echo [3/5] Running Google Test via CTest...
ctest --test-dir %BUILD_DIR% --output-on-failure
if errorlevel 1 goto :error
echo.

echo [4/5] Generating coverage report with gcovr...
call python -m gcovr --root . --filter "src/.*" --exclude "test/.*" --exclude "src/main.cpp" --print-summary --xml coverage.xml --html --html-details coverage.html
if errorlevel 1 goto :error
echo.

echo [5/5] Coverage table (src only, main.cpp excluded)...
call python -m gcovr --root . --filter "src/.*" --exclude "src/main.cpp" --exclude "test/.*" --txt
if errorlevel 1 goto :error
echo.

echo Opening coverage.html in browser...
if not exist "%~dp0coverage.html" goto :error
start "" "%~dp0coverage.html"

echo.
echo ========================================
echo SUCCESS
echo Tests passed.
echo Coverage report: coverage.html
echo ========================================
pause
exit /b 0

:error
echo.
echo ========================================
echo FAILURE
echo Build, tests or coverage step failed.
echo Check the error messages above.
echo ========================================
pause
exit /b 1
