@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"
set "ROOT=%CD%"
set "BUILD_DIR=%ROOT%\build"
set "COVERAGE_DIR=%ROOT%\coverage\html"
set "TEST_EXE=%BUILD_DIR%\Debug\task_02_tests.exe"
set "RESULT=0"

echo ==========================================
echo  LAB 2 - BUILD, GOOGLE TEST AND COVERAGE
echo ==========================================

echo.
echo [1/5] Checking required tools...
where cmake.exe >nul 2>nul
if errorlevel 1 (
    echo ERROR: CMake was not found in PATH.
    set "RESULT=1"
    goto finish
)
where OpenCppCoverage.exe >nul 2>nul
if errorlevel 1 (
    echo ERROR: OpenCppCoverage.exe was not found in PATH.
    echo Install OpenCppCoverage and add its installation folder to PATH.
    set "RESULT=1"
    goto finish
)

echo.
echo [2/5] Configuring Debug build...
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cmake "%ROOT%" -B "%BUILD_DIR%" -G "Visual Studio 18 2026"
if errorlevel 1 (
    echo ERROR: CMake configuration failed.
    set "RESULT=1"
    goto finish
)

echo.
echo [3/5] Building project with debug symbols...
cmake --build "%BUILD_DIR%" --config Debug --clean-first
if errorlevel 1 (
    echo ERROR: Build failed.
    set "RESULT=1"
    goto finish
)

if not exist "%TEST_EXE%" (
    echo ERROR: Test executable was not found: "%TEST_EXE%"
    set "RESULT=1"
    goto finish
)

echo.
echo [4/5] Running Google Test...
ctest --test-dir "%BUILD_DIR%" -C Debug --output-on-failure
if errorlevel 1 (
    echo ERROR: One or more tests failed.
    set "RESULT=1"
    goto finish
)

echo.
echo [5/5] Generating OpenCppCoverage report...
if exist "%COVERAGE_DIR%" rmdir /s /q "%COVERAGE_DIR%"
if not exist "%ROOT%\coverage" mkdir "%ROOT%\coverage"
OpenCppCoverage.exe --sources "%ROOT%\src" --export_type=html:"%COVERAGE_DIR%" -- "%TEST_EXE%"
if errorlevel 1 (
    echo ERROR: OpenCppCoverage failed. Check Debug symbols and PDB files.
    set "RESULT=1"
    goto finish
)

if exist "%COVERAGE_DIR%\index.html" (
    echo.
    echo Coverage report successfully generated:
    echo "%COVERAGE_DIR%\index.html"
    start "" "%COVERAGE_DIR%\index.html"
) else (
    echo ERROR: HTML report was not created.
    set "RESULT=1"
)

:finish
echo.
echo ==========================================
if "%RESULT%"=="0" (
    echo  ALL OPERATIONS COMPLETED SUCCESSFULLY
) else (
    echo  COMPLETED WITH ERRORS. Check messages above.
)
echo ==========================================
echo.
echo Press any key to close this window...
pause >nul
exit /b %RESULT%
