@echo off
setlocal EnableExtensions
chcp 65001 >nul
title Variant 4 - Build, Google Test and Coverage

cd /d "%~dp0"
set "PROJECT_DIR=%CD%"
set "BUILD_DIR=%PROJECT_DIR%\build"
set "HTML_DIR=%PROJECT_DIR%\coverage_html"
set "XML_FILE=%PROJECT_DIR%\coverage.xml"
set "OPENCPP_EXE="

for /f "delims=" %%I in ('where OpenCppCoverage.exe 2^>nul') do (
    if not defined OPENCPP_EXE set "OPENCPP_EXE=%%I"
)

echo ==================================================
echo Variant 4 - Build, Google Test and Code Coverage
echo ==================================================
echo.

where cmake >nul 2>nul
if errorlevel 1 (
    echo ERROR: CMake was not found in PATH.
    goto :failed
)

rem Remove old coverage artifacts so that only the current run is displayed.
if exist "%HTML_DIR%" rmdir /s /q "%HTML_DIR%"
if exist "%XML_FILE%" del /q "%XML_FILE%"

echo Configuring project...
cmake -S "%PROJECT_DIR%" -B "%BUILD_DIR%" -DBUILD_TESTING=ON -DENABLE_COVERAGE=ON
if errorlevel 1 goto :failed

echo.
echo Building application and tests...
cmake --build "%BUILD_DIR%" --config Debug --parallel
if errorlevel 1 goto :failed

echo.
echo Running unit tests with CTest...
ctest --test-dir "%BUILD_DIR%" -C Debug --output-on-failure
if errorlevel 1 goto :tests_failed

set "TEST_EXE=%BUILD_DIR%\test\Variant4_Tests.exe"
if not exist "%TEST_EXE%" set "TEST_EXE=%BUILD_DIR%\test\Debug\Variant4_Tests.exe"
if not exist "%TEST_EXE%" set "TEST_EXE=%BUILD_DIR%\test\Release\Variant4_Tests.exe"

if not exist "%TEST_EXE%" (
    echo.
    echo WARNING: Test executable was not found for coverage collection.
    goto :coverage_unavailable
)

if defined OPENCPP_EXE (
    echo.
    echo Running test executable under OpenCppCoverage...
    "%OPENCPP_EXE%" --sources "%PROJECT_DIR%\src" --export_type=html:"%HTML_DIR%" --export_type=cobertura:"%XML_FILE%" -- "%TEST_EXE%" --gtest_color=no --gtest_brief=1
    if errorlevel 1 (
        echo WARNING: OpenCppCoverage could not collect coverage.
        goto :coverage_unavailable
    )
    echo.
    echo Coverage report: %HTML_DIR%\index.html
    echo Cobertura report: %XML_FILE%
    if exist "%HTML_DIR%\index.html" start "" "%HTML_DIR%\index.html"
    goto :success
)

where gcovr >nul 2>nul
if not errorlevel 1 (
    echo.
    echo Collecting coverage with gcovr...
    if not exist "%HTML_DIR%" mkdir "%HTML_DIR%"
    gcovr --root "%PROJECT_DIR%" --filter "%PROJECT_DIR%/src/" --html-details "%HTML_DIR%\index.html" --xml-pretty -o "%XML_FILE%" --print-summary
    if errorlevel 1 goto :coverage_unavailable
    echo.
    echo Coverage report: %HTML_DIR%\index.html
    echo Cobertura report: %XML_FILE%
    if exist "%HTML_DIR%\index.html" start "" "%HTML_DIR%\index.html"
    goto :success
)

:coverage_unavailable
echo.
echo All unit tests passed, but no coverage utility was found.
echo Install OpenCppCoverage or gcovr to generate a coverage report.

:success
echo.
echo ==================================================
echo BUILD AND TEST RUN COMPLETED
echo ==================================================
pause
exit /b 0

:tests_failed
echo.
echo ERROR: One or more unit tests failed.
goto :failed

:failed
echo.
echo BUILD OR TEST STEP FAILED.
pause
exit /b 1