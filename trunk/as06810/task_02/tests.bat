@echo off
rem ============================================================
rem  Lab 2, as06810, variant 7
rem  Build + Google Test + Google Mock + coverage report
rem  Usage: run_tests.bat [/nopause]
rem ============================================================
setlocal EnableDelayedExpansion
pushd "%~dp0"

set "BUILD_DIR=build_tests"
set "EXIT_CODE=0"
set "NOPAUSE=0"
if /I "%~1"=="/nopause" set "NOPAUSE=1"

rem ---------- 1. Find CMake ----------
set "CMAKE_EXE="
where cmake >nul 2>&1 && set "CMAKE_EXE=cmake"
if not defined CMAKE_EXE if exist "%ProgramFiles%\CMake\bin\cmake.exe" set "CMAKE_EXE=%ProgramFiles%\CMake\bin\cmake.exe"
if not defined CMAKE_EXE if exist "%ProgramFiles(x86)%\CMake\bin\cmake.exe" set "CMAKE_EXE=%ProgramFiles(x86)%\CMake\bin\cmake.exe"
if not defined CMAKE_EXE (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if exist "!VSWHERE!" (
        for /f "usebackq delims=" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
            if exist "%%I\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
                set "CMAKE_EXE=%%I\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
            )
        )
    )
)
if not defined CMAKE_EXE (
    echo [ERROR] CMake not found. Install CMake or Visual Studio C++ tools.
    set "EXIT_CODE=2"
    goto finish
)
echo [INFO] CMake: !CMAKE_EXE!

rem ---------- 2. Find Python (used for report tables) ----------
set "PYTHON_EXE="
where py >nul 2>&1 && py -c "import sys" >nul 2>&1 && set "PYTHON_EXE=py"
if not defined PYTHON_EXE where python >nul 2>&1 && python -c "import sys" >nul 2>&1 && set "PYTHON_EXE=python"
if defined PYTHON_EXE (
    echo [INFO] Python: !PYTHON_EXE!
) else (
    echo [INFO] Python not found; coverage table will be skipped.
)

rem ---------- 3. Choose toolchain ----------
rem GCC is preferred when available: it gives gcov data for gcovr.
rem Otherwise the default Visual Studio/MSVC generator is used and
rem OpenCppCoverage measures the coverage.
set "GEN_ARGS="
set "WITH_GCOV=OFF"
where g++ >nul 2>&1 && (
    where ninja >nul 2>&1 && set "GEN_ARGS=-G Ninja"
    if not defined GEN_ARGS where mingw32-make >nul 2>&1 && set "GEN_ARGS=-G "MinGW Makefiles""
    if defined GEN_ARGS set "WITH_GCOV=ON"
)
set "BUILD_TYPE_ARG="
if defined GEN_ARGS (
    echo [INFO] Generator: !GEN_ARGS! ^(GCC, coverage via gcovr^)
    set "BUILD_TYPE_ARG=-DCMAKE_BUILD_TYPE=Debug"
) else (
    echo [INFO] Generator: CMake default ^(Visual Studio/MSVC, coverage via OpenCppCoverage^)
)

rem ---------- 4. Configure ----------
echo.
echo ==== 1/4. Configure ====
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
"!CMAKE_EXE!" -S . -B "%BUILD_DIR%" !GEN_ARGS! !BUILD_TYPE_ARG! -DAS06810_COVERAGE=!WITH_GCOV!
if errorlevel 1 (
    echo [ERROR] CMake configuration failed.
    set "EXIT_CODE=1"
    goto finish
)

rem ---------- 5. Build ----------
echo.
echo ==== 2/4. Build ====
"!CMAKE_EXE!" --build "%BUILD_DIR%" --config Debug
if errorlevel 1 (
    echo [ERROR] Build failed.
    set "EXIT_CODE=1"
    goto finish
)

set "TEST_EXE=%BUILD_DIR%\test\Debug\as06810_unit_tests.exe"
if not exist "!TEST_EXE!" set "TEST_EXE=%BUILD_DIR%\test\as06810_unit_tests.exe"
if not exist "!TEST_EXE!" (
    echo [ERROR] Test executable not found.
    set "EXIT_CODE=1"
    goto finish
)

rem ---------- 6. Tests ----------
echo.
echo ==== 3/4. Google Test ====
set "GTEST_XML=%TEMP%\as06810_gtest\test_report.xml"
del /q "!GTEST_XML!" >nul 2>&1
ctest --test-dir "%BUILD_DIR%" -C Debug --output-on-failure > tests_log.txt 2>&1
if errorlevel 1 set "EXIT_CODE=1"
type tests_log.txt

del /q "%CD%\tests_junit.xml" >nul 2>&1
if exist "!GTEST_XML!" (
    copy /y "!GTEST_XML!" "%CD%\tests_junit.xml" >nul
    if exist "%CD%\tests_junit.xml" (
        if defined PYTHON_EXE (
            echo.
            !PYTHON_EXE! test\test_report.py tests_junit.xml --sanitize
            if errorlevel 1 set "EXIT_CODE=1"
        )
    ) else (
        echo [WARNING] Cannot copy the Google Test XML report.
    )
) else (
    echo [WARNING] Detailed Google Test XML report was not generated.
)

rem ---------- 7. Coverage ----------
echo.
echo ==== 4/4. Coverage ====
if exist coverage rmdir /s /q coverage
mkdir coverage

if "!WITH_GCOV!"=="ON" (
    if not defined PYTHON_EXE (
        echo [WARNING] Python not found; coverage is skipped.
        goto coverage_done
    )
    !PYTHON_EXE! -m gcovr --version >nul 2>&1
    if errorlevel 1 (
        echo [WARNING] gcovr is not installed. Run: !PYTHON_EXE! -m pip install gcovr
        goto coverage_done
    )
    !PYTHON_EXE! -m gcovr -r . --filter ".*src[\\/]" --exclude ".*main[.]cpp" --print-summary > coverage_gcovr_summary.txt 2>&1 "%BUILD_DIR%"
    !PYTHON_EXE! -m gcovr -r . --filter ".*src[\\/]" --exclude ".*main[.]cpp" --html-details coverage\index.html "%BUILD_DIR%"
    !PYTHON_EXE! -m gcovr -r . --filter ".*src[\\/]" --exclude ".*main[.]cpp" --xml coverage\coverage.xml "%BUILD_DIR%"
    !PYTHON_EXE! test\coverage_report.py coverage\coverage.xml > coverage_summary.txt 2>&1
    type coverage_summary.txt
    goto coverage_done
)

set "OPENCPP="
where OpenCppCoverage >nul 2>&1 && set "OPENCPP=OpenCppCoverage"
if not defined OPENCPP if exist "%ProgramFiles%\OpenCppCoverage\OpenCppCoverage.exe" set "OPENCPP=%ProgramFiles%\OpenCppCoverage\OpenCppCoverage.exe"
if not defined OPENCPP if exist "%ProgramFiles(x86)%\OpenCppCoverage\OpenCppCoverage.exe" set "OPENCPP=%ProgramFiles(x86)%\OpenCppCoverage\OpenCppCoverage.exe"
if not defined OPENCPP (
    echo [WARNING] OpenCppCoverage not found; coverage is skipped.
    echo           Install it with: winget install OpenCppCoverage.OpenCppCoverage
    goto coverage_done
)

echo [INFO] Coverage tool: !OPENCPP!
"!OPENCPP!" --sources "%CD%\src" --excluded_sources "*main.cpp" --export_type=html:"%CD%\coverage" -- "!TEST_EXE!" --gtest_color=no > coverage_log.txt 2>&1
if errorlevel 1 (
    echo [WARNING] OpenCppCoverage failed; see coverage_log.txt
    goto coverage_done
)
if defined PYTHON_EXE (
    !PYTHON_EXE! test\coverage_report.py coverage > coverage_summary.txt 2>&1
    type coverage_summary.txt
) else (
    echo [INFO] Python not found; open coverage\index.html in a browser.
)

:coverage_done
del LastCoverageResults.log >nul 2>&1
echo.
if "!EXIT_CODE!"=="0" (echo RESULT: OK) else (echo RESULT: FAILED, code !EXIT_CODE!)

:finish
popd
if "!NOPAUSE!"=="0" pause
exit /b !EXIT_CODE!
