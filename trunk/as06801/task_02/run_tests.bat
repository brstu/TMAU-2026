@echo off
setlocal EnableExtensions
chcp 65001 >nul
title Lab 2 - Build, Google Test and Coverage
cd /d "%~dp0"

set "PROJECT_DIR=%CD%"
set "BUILD_DIR=%PROJECT_DIR%\build_tests"
set "HTML_DIR=%PROJECT_DIR%\coverage_html"
set "XML_FILE=%PROJECT_DIR%\coverage.xml"
set "OPENCPP_EXE="
for /f "delims=" %%I in ('where OpenCppCoverage.exe 2^>nul') do (
    if not defined OPENCPP_EXE set "OPENCPP_EXE=%%I"
)

echo ==================================================
echo  Lab 2: build, unit tests and code coverage
echo ==================================================

where cmake >nul 2>nul
if errorlevel 1 (
    echo ERROR: CMake was not found in PATH.
    goto :failed
)

rem Remove old reports so that only the current run is shown.
if exist "%HTML_DIR%" rmdir /s /q "%HTML_DIR%"
if exist "%XML_FILE%" del /q "%XML_FILE%"
if exist "%BUILD_DIR%" del /s /q "%BUILD_DIR%\*.gcda" >nul 2>nul

echo.
echo [1/4] Configure project (cmake)...
cmake -S "%PROJECT_DIR%" -B "%BUILD_DIR%" -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
if errorlevel 1 goto :failed

echo.
echo [2/4] Build application and tests (cmake --build)...
cmake --build "%BUILD_DIR%" --config Debug
if errorlevel 1 goto :failed

echo.
echo [3/4] Run unit tests (ctest)...
pushd "%BUILD_DIR%"
ctest -C Debug --verbose --output-junit test_report.xml
set "TEST_RESULT=%errorlevel%"
popd
if not "%TEST_RESULT%"=="0" (
    echo.
    echo ERROR: one or more unit tests failed.
    goto :failed
)
echo Test report: %BUILD_DIR%\test_report.xml

echo.
echo [4/4] Code coverage...
if defined OPENCPP_EXE (
    set "TEST_EXE=%BUILD_DIR%\bin\unit_tests.exe"
    if not exist "%BUILD_DIR%\bin\unit_tests.exe" set "TEST_EXE=%BUILD_DIR%\bin\Debug\unit_tests.exe"
    "%OPENCPP_EXE%" --sources "%PROJECT_DIR%\src" --export_type=html:"%HTML_DIR%" --export_type=cobertura:"%XML_FILE%" -- "%TEST_EXE%" --gtest_color=no
    if errorlevel 1 goto :coverage_unavailable
    goto :coverage_done
)

where gcovr >nul 2>nul
if not errorlevel 1 (
    if not exist "%HTML_DIR%" mkdir "%HTML_DIR%"
    gcovr --root "%PROJECT_DIR%" --object-directory "%BUILD_DIR%" --filter "src/" --exclude "src/main.cpp" --exclude "src/PlotLauncher.cpp" --print-summary --txt - --html-details "%HTML_DIR%\index.html" --cobertura "%XML_FILE%"
    if errorlevel 1 goto :coverage_unavailable
    goto :coverage_done
)
goto :coverage_unavailable

:coverage_done
echo.
echo Coverage report: %HTML_DIR%\index.html
echo Cobertura report: %XML_FILE%
goto :success

:coverage_unavailable
echo.
echo All tests passed, but no coverage report was produced.
echo Install OpenCppCoverage (MSVC) or gcovr (pip install gcovr, MinGW).

:success
echo.
echo ==================================================
echo  BUILD AND TEST RUN COMPLETED
echo ==================================================
pause
exit /b 0

:failed
echo.
echo BUILD OR TEST STEP FAILED.
pause
exit /b 1
