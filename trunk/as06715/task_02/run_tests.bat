@echo off
setlocal EnableExtensions
chcp 65001 >nul
title Variant 21 - Build, Google Test and OpenCppCoverage

cd /d "%~dp0"
set "PROJECT_DIR=%CD%"
set "BUILD_DIR=%PROJECT_DIR%\build"
set "HTML_DIR=%PROJECT_DIR%\coverage_html"
set "XML_FILE=%PROJECT_DIR%\coverage.xml"
set "SUMMARY_FILE=%PROJECT_DIR%\coverage_summary.txt"
set "OPENCPP_EXE="

for /f "delims=" %%I in ('where OpenCppCoverage.exe 2^>nul') do (
    if not defined OPENCPP_EXE set "OPENCPP_EXE=%%I"
)

echo ==================================================
echo Variant 21 - Build, Google Test and Code Coverage
echo ==================================================
echo.

where cmake >nul 2>nul
if errorlevel 1 (
    echo ERROR: CMake was not found in PATH.
    goto :failed
)

if exist "%HTML_DIR%" rmdir /s /q "%HTML_DIR%"
if exist "%XML_FILE%" del /q "%XML_FILE%"
if exist "%SUMMARY_FILE%" del /q "%SUMMARY_FILE%"

echo Configuring project...
cmake -S "%PROJECT_DIR%" -B "%BUILD_DIR%" -DBUILD_TESTING=ON -DENABLE_COVERAGE=ON
if errorlevel 1 goto :failed

echo.
echo Building application and tests...
cmake --build "%BUILD_DIR%" --config Debug --parallel
if errorlevel 1 goto :failed

echo.
echo Running unit tests...
ctest --test-dir "%BUILD_DIR%" -C Debug --output-on-failure
if errorlevel 1 goto :tests_failed

set "TEST_EXE=%BUILD_DIR%\test\variant21_tests.exe"

if not defined OPENCPP_EXE (
    echo.
    echo WARNING: OpenCppCoverage.exe not found in PATH.
    echo Install it from https://github.com/OpenCppCoverage/OpenCppCoverage/releases
    goto :coverage_unavailable
)

echo.
echo Collecting coverage with OpenCppCoverage...
"%OPENCPP_EXE%" ^
    --sources "%PROJECT_DIR%\src\*" ^
    --excluded_sources "%PROJECT_DIR%\test\*" ^
    --excluded_sources "%BUILD_DIR%\_deps\*" ^
    --excluded_sources "%BUILD_DIR%\googletest-*" ^
    --export_type=html:"%HTML_DIR%" ^
    --export_type=cobertura:"%XML_FILE%" ^
    -- "%TEST_EXE%" --gtest_brief=1 --gtest_color=no
if errorlevel 1 (
    echo WARNING: OpenCppCoverage could not collect coverage.
    goto :coverage_unavailable
)

if not exist "%XML_FILE%" (
    echo WARNING: Coverage XML was not generated.
    goto :coverage_unavailable
)

echo.
echo Extracting overall line coverage from Cobertura XML...
powershell -NoProfile -Command ^
    "$xml = [xml](Get-Content -Raw '%XML_FILE%'); " ^
    "$lineRate = [double]$xml.coverage.'line-rate' * 100.0; " ^
    "$branchRate = [double]$xml.coverage.'branch-rate' * 100.0; " ^
    "$linesCovered = [int]$xml.coverage.'lines-covered'; " ^
    "$linesValid = [int]$xml.coverage.'lines-valid'; " ^
    "$summary = 'Overall line coverage: {0:F2}%% ({1}/{2})' -f $lineRate, $linesCovered, $linesValid; " ^
    "$summary | Tee-Object -FilePath '%SUMMARY_FILE%' -Append; " ^
    "'Branch coverage: {0:F2}%%' -f $branchRate | Tee-Object -FilePath '%SUMMARY_FILE%' -Append"

echo.
echo Coverage reports:
echo   HTML:      %HTML_DIR%\index.html
echo   Cobertura: %XML_FILE%
echo   Summary:   %SUMMARY_FILE%
echo.

if exist "%HTML_DIR%\index.html" start "" "%HTML_DIR%\index.html"
goto :success

:coverage_unavailable
echo.
echo Unit tests passed, but coverage could not be collected.
goto :success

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