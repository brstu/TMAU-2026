
@echo off
setlocal EnableExtensions EnableDelayedExpansion

chcp 65001 >nul
cd /d "%~dp0"

REM ============================================================
REM Initial configuration
REM ============================================================

set "ORIGINAL_DIR=%CD%"
set "MSYS2_BIN=D:\MSYS2\ucrt64\bin"
set "MSYS2_BIN_FWD=D:/MSYS2/ucrt64/bin"

set "BUILD_DIR=build_tests_gcc_ascii"
set "PYTHON_CMD="
set "VIRTUAL_DRIVE="
set "EXIT_CODE=1"

echo.
echo ============================================================
echo              TMAU TASK 02 - GCC + GCOVR
echo ============================================================

REM ============================================================
REM Check MSYS2 UCRT64
REM ============================================================

echo.
echo Checking MSYS2 UCRT64...

if not exist "%MSYS2_BIN%\g++.exe" (
    echo ERROR: GCC was not found.
    goto :finish
)

if not exist "%MSYS2_BIN%\gcc.exe" (
    echo ERROR: GCC C compiler was not found.
    goto :finish
)

if not exist "%MSYS2_BIN%\gcov.exe" (
    echo ERROR: GCOV was not found.
    goto :finish
)

if not exist "%MSYS2_BIN%\mingw32-make.exe" (
    echo ERROR: MinGW Make was not found.
    goto :finish
)

REM Используем только D:\MSYS2.
set "PATH=%MSYS2_BIN%;%PATH%"

where.exe gcov.exe >nul 2>nul
if errorlevel 1 (
    echo ERROR: gcov.exe cannot be found in PATH.
    goto :finish
)

echo.
echo Selected GCOV:
gcov.exe --version

where cmake >nul 2>nul
if errorlevel 1 (
    echo ERROR: CMake was not found.
    goto :finish
)

echo.
echo GCC:
"%MSYS2_BIN%\g++.exe" --version

echo.
echo GCOV:
"%MSYS2_BIN%\gcov.exe" --version

echo.
echo MinGW Make:
"%MSYS2_BIN%\mingw32-make.exe" --version

REM ============================================================
REM Create temporary ASCII-only drive
REM ============================================================

echo.
echo ============================================================
echo              PREPARE ASCII BUILD PATH
echo ============================================================

for %%D in (Z Y X W V U T S R Q P N M L K J I H G F E) do (
    if not defined VIRTUAL_DRIVE (
        if not exist %%D:\NUL (
            set "VIRTUAL_DRIVE=%%D:"
        )
    )
)

if not defined VIRTUAL_DRIVE (
    echo ERROR: No free drive letter is available.
    goto :finish
)

echo Original directory:
echo %ORIGINAL_DIR%

echo.
echo Temporary drive: !VIRTUAL_DRIVE!

subst !VIRTUAL_DRIVE! "%ORIGINAL_DIR%"

if errorlevel 1 (
    echo ERROR: Could not create temporary drive.
    goto :finish
)

cd /d !VIRTUAL_DRIVE!\

echo.
echo Build directory:
echo !VIRTUAL_DRIVE!\%BUILD_DIR%

REM ============================================================
REM Check Python
REM ============================================================

echo.
echo ============================================================
echo                  CHECK PYTHON
echo ============================================================

where python >nul 2>nul

if not errorlevel 1 (
    set "PYTHON_CMD=python"
) else (
    where py >nul 2>nul
    if not errorlevel 1 (
        set "PYTHON_CMD=py -3"
    )
)

if not defined PYTHON_CMD (
    echo ERROR: Python was not found.
    goto :finish
)

REM ============================================================
REM Check gcovr
REM ============================================================

echo.
echo ============================================================
echo                  CHECK GCOVR
echo ============================================================

%PYTHON_CMD% -m gcovr --version >nul 2>nul

if errorlevel 1 (
    echo Installing gcovr...

    %PYTHON_CMD% -m pip install --user gcovr

    if errorlevel 1 (
        echo ERROR: Could not install gcovr.
        goto :finish
    )
)

%PYTHON_CMD% -m gcovr --version

REM ============================================================
REM Configure CMake
REM ============================================================

echo.
echo ============================================================
echo                  CONFIGURE PROJECT
echo ============================================================

echo Build directory: %BUILD_DIR%
echo Compiler: GCC
echo Coverage: ON

cmake -S . -B "%BUILD_DIR%" ^
    -G "MinGW Makefiles" ^
    -DCMAKE_C_COMPILER="%MSYS2_BIN_FWD%/gcc.exe" ^
    -DCMAKE_CXX_COMPILER="%MSYS2_BIN_FWD%/g++.exe" ^
    -DCMAKE_MAKE_PROGRAM="%MSYS2_BIN_FWD%/mingw32-make.exe" ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DENABLE_COVERAGE=ON ^
    -DBUILD_TESTING=ON

if errorlevel 1 (
    echo ERROR: CMake configuration failed.
    goto :finish
)

REM ============================================================
REM Build project
REM ============================================================

echo.
echo ============================================================
echo                    BUILD PROJECT
echo ============================================================

cmake --build "%BUILD_DIR%" --parallel

if errorlevel 1 (
    echo ERROR: Build failed.
    goto :finish
)

REM ============================================================
REM Clear old coverage counters
REM ============================================================

echo.
echo Clearing old coverage counters...

for /r "%BUILD_DIR%" %%F in (*.gcda) do (
    if exist "%%F" del /f /q "%%F" >nul 2>nul
)

REM ============================================================
REM Run Google Tests
REM ============================================================

echo.
echo ============================================================
echo                    RUN GOOGLE TESTS
echo ============================================================

ctest --test-dir "%BUILD_DIR%" ^
    -C Debug ^
    --output-on-failure ^
    --verbose ^
    --output-junit "%BUILD_DIR%\test_report.xml"

if errorlevel 1 (
    echo.
    echo ERROR: Tests failed.
    goto :finish
)

echo.
echo All tests passed.
echo XML test report: %BUILD_DIR%\test_report.xml

REM ============================================================
REM Prepare coverage directory
REM ============================================================

echo.
echo ============================================================
echo                   GENERATE COVERAGE
echo ============================================================

if not exist "%BUILD_DIR%\coverage_html" (
    mkdir "%BUILD_DIR%\coverage_html"
)

REM ============================================================
REM Common gcovr filters
REM ============================================================

REM ВАЖНО:
REM Пути относительно корня проекта начинаются с src/,
REM поэтому используем src/.*, а не .*/src/.*

REM ============================================================
REM Generate HTML coverage
REM ============================================================

echo.
echo Generating HTML report...

%PYTHON_CMD% -m gcovr ^
    --root . ^
    --object-directory "%BUILD_DIR%" ^
    --gcov-executable gcov.exe ^
    --filter "src/.*" ^
    --exclude "src/main\.cpp" ^
    --html-details "%BUILD_DIR%\coverage_html\index.html"

if errorlevel 1 (
    echo ERROR: HTML coverage generation failed.
    goto :finish
)

REM ============================================================
REM Generate Cobertura XML
REM ============================================================

echo.
echo Generating XML report...

%PYTHON_CMD% -m gcovr ^
    --root . ^
    --object-directory "%BUILD_DIR%" ^
    --gcov-executable gcov.exe ^
    --filter "src/.*" ^
    --exclude "src/main\.cpp" ^
    --xml-pretty ^
    -o "%BUILD_DIR%\coverage.xml"

if errorlevel 1 (
    echo ERROR: XML coverage generation failed.
    goto :finish
)

REM ============================================================
REM Generate JSON summary
REM ============================================================

echo.
echo Generating JSON summary...

%PYTHON_CMD% -m gcovr ^
    --root . ^
    --object-directory "%BUILD_DIR%" ^
    --gcov-executable gcov.exe ^
    --filter "src/.*" ^
    --exclude "src/main\.cpp" ^
    --json-summary-pretty ^
    --json-summary "%BUILD_DIR%\coverage-summary.json"

if errorlevel 1 (
    echo ERROR: JSON summary generation failed.
    goto :finish
)

REM ============================================================
REM Display coverage table
REM ============================================================

echo.
echo ============================================================
echo                  TEST COVERAGE RESULTS
echo ============================================================

powershell -NoProfile -ExecutionPolicy Bypass -Command ^
    "$ErrorActionPreference = 'Stop';" ^
    "$p = Join-Path (Get-Location) '%BUILD_DIR%\coverage-summary.json';" ^
    "$data = Get-Content -Raw -Encoding UTF8 $p | ConvertFrom-Json;" ^
    "$rows = @();" ^
    "foreach ($file in $data.files) {" ^
    "  $lc = [int]$file.line_covered;" ^
    "  $lt = [int]$file.line_total;" ^
    "  $fc = [int]$file.function_covered;" ^
    "  $ft = [int]$file.function_total;" ^
    "  $bc = [int]$file.branch_covered;" ^
    "  $bt = [int]$file.branch_total;" ^
    "  if ($lt -gt 0) { $lp = 100.0*$lc/$lt } else { $lp = 0 };" ^
    "  if ($ft -gt 0) { $fp = 100.0*$fc/$ft } else { $fp = 0 };" ^
    "  if ($bt -gt 0) { $bp = 100.0*$bc/$bt } else { $bp = 0 };" ^
    "  $lineText = '{0:N1}{1} ({2}/{3})' -f $lp,[char]37,$lc,$lt;" ^
    "  $functionText = '{0:N1}{1} ({2}/{3})' -f $fp,[char]37,$fc,$ft;" ^
    "  if ($bt -gt 0) { $branchText = '{0:N1}{1} ({2}/{3})' -f $bp,[char]37,$bc,$bt } else { $branchText = 'n/a (0/0)' };" ^
    "  $name = [IO.Path]::GetFileName([string]$file.filename);" ^
    "  $rows += [pscustomobject]@{File=$name; Lines=$lineText; Functions=$functionText; Branches=$branchText};" ^
    "};" ^
    "if ($rows.Count -eq 0) { throw 'No source coverage rows found in JSON summary.' };" ^
    "$lc = [int]$data.line_covered; $lt = [int]$data.line_total;" ^
    "$fc = [int]$data.function_covered; $ft = [int]$data.function_total;" ^
    "$bc = [int]$data.branch_covered; $bt = [int]$data.branch_total;" ^
    "if ($lt -gt 0) { $lp=100.0*$lc/$lt } else { $lp=0 };" ^
    "if ($ft -gt 0) { $fp=100.0*$fc/$ft } else { $fp=0 };" ^
    "if ($bt -gt 0) { $bp=100.0*$bc/$bt } else { $bp=0 };" ^
    "$lineText = '{0:N1}{1} ({2}/{3})' -f $lp,[char]37,$lc,$lt;" ^
    "$functionText = '{0:N1}{1} ({2}/{3})' -f $fp,[char]37,$fc,$ft;" ^
    "if ($bt -gt 0) { $branchText = '{0:N1}{1} ({2}/{3})' -f $bp,[char]37,$bc,$bt } else { $branchText = 'n/a (0/0)' };" ^
    "$rows += [pscustomobject]@{File='TOTAL'; Lines=$lineText; Functions=$functionText; Branches=$branchText};" ^
    "$rows | Format-Table -AutoSize | Out-String -Width 220 | Write-Host;"

if errorlevel 1 (
    echo ERROR: Could not display coverage summary.
    goto :finish
)

REM ============================================================
REM Successful completion
REM ============================================================

set "EXIT_CODE=0"

echo.
echo ============================================================
echo                    TASK 02 COMPLETE
echo ============================================================

echo.
echo Test report:     %BUILD_DIR%\test_report.xml
echo Coverage XML:    %BUILD_DIR%\coverage.xml
echo Coverage HTML:   %BUILD_DIR%\coverage_html\index.html
echo Coverage JSON:   %BUILD_DIR%\coverage-summary.json

REM ============================================================
REM Cleanup
REM ============================================================

:finish

if defined VIRTUAL_DRIVE (
    cd /d "%ORIGINAL_DIR%"
    subst !VIRTUAL_DRIVE! /d >nul 2>nul
)

echo.
pause

endlocal & exit /b %EXIT_CODE%
