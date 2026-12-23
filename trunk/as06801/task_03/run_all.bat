@echo off
setlocal EnableExtensions
chcp 65001 >nul
title Lab 3 - Build, Google Test and Doxygen
cd /d "%~dp0"

echo ==================================================
echo  [STEP 1/5] Configure project (CMake)
echo ==================================================
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto :failed

echo.
echo ==================================================
echo  [STEP 2/5] Build application and tests
echo ==================================================
cmake --build build --config Release
if errorlevel 1 goto :failed

echo.
echo ==================================================
echo  [STEP 3/5] Run unit tests (Google Test via CTest)
echo ==================================================
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto :failed

echo.
echo ==================================================
echo  [STEP 4/5] Generate Doxygen documentation
echo ==================================================
set "DOXYGEN_CMD="
if defined DOXYGEN_EXE if exist "%DOXYGEN_EXE%" set "DOXYGEN_CMD=%DOXYGEN_EXE%"
if not defined DOXYGEN_CMD (
    for /f "delims=" %%I in ('where doxygen.exe 2^>nul') do (
        if not defined DOXYGEN_CMD set "DOXYGEN_CMD=%%I"
    )
)
if not defined DOXYGEN_CMD if exist "%ProgramFiles%\doxygen\bin\doxygen.exe" set "DOXYGEN_CMD=%ProgramFiles%\doxygen\bin\doxygen.exe"
if not defined DOXYGEN_CMD (
    echo WARNING: Doxygen not found in PATH. Install it or set DOXYGEN_EXE.
    echo Existing HTML documentation is kept in doc\html\index.html.
    goto :examples
)
"%DOXYGEN_CMD%" Doxyfile
if errorlevel 1 (
    echo ERROR: Doxygen documentation generation failed.
    goto :failed
)
echo Documentation: %CD%\doc\html\index.html

:examples
echo.
echo ==================================================
echo  [STEP 5/5] Generate report examples and plots
echo ==================================================
set "EXE=build\bin\pid_task_03.exe"
if not exist "%EXE%" set "EXE=build\bin\Release\pid_task_03.exe"
if exist "%EXE%" (
    "%EXE%" --examples --quiet
    echo Examples: %CD%\output\examples
) else (
    echo WARNING: pid_task_03.exe not found, examples skipped.
)

echo.
echo ==================================================
echo  BUILD, TEST AND DOCUMENTATION COMPLETED
echo ==================================================
pause
exit /b 0

:failed
echo.
echo ERROR: One of the steps failed.
pause
exit /b 1
