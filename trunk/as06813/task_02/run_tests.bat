@echo off
chcp 65001 >nul
setlocal

echo ==========================================
echo TMAU Lab 2 - build, unit tests and coverage
echo ==========================================

where g++ >nul 2>nul
if errorlevel 1 (
    echo ERROR: g++ not found. Add MSYS2 UCRT64 bin to PATH.
    exit /b 1
)
where cmake >nul 2>nul
if errorlevel 1 (
    echo ERROR: cmake not found in PATH.
    exit /b 1
)

if not exist build mkdir build
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON -DBUILD_TESTING=ON
if errorlevel 1 goto :failed

cmake --build build --parallel
if errorlevel 1 goto :failed

ctest --test-dir build --output-on-failure
if errorlevel 1 goto :failed

py -3 -m gcovr --version >nul 2>nul
if errorlevel 1 (
    echo gcovr not found. Installing it with Python pip...
    py -3 -m pip install --user gcovr
    if errorlevel 1 (
        echo WARNING: gcovr installation failed. Unit tests passed, but coverage report was not generated.
        echo Install manually: py -3 -m pip install --user gcovr
        goto :success
    )
)

if not exist build\coverage mkdir build\coverage
py -3 -m gcovr --root . --filter "src/.*" --txt --html-details build/coverage/index.html --print-summary
if errorlevel 1 goto :failed

echo.
echo HTML coverage report: build\coverage\index.html
:success
echo.
echo All available checks completed.
pause
exit /b 0

:failed
echo.
echo ERROR: build, tests or coverage generation failed.
pause
exit /b 1
