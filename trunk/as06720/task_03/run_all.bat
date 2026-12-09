@echo off
title task_03 (as06720, variant 15) - build, tests, simulation, docs
setlocal EnableDelayedExpansion
cd /d "%~dp0"

rem ------------------------------------------------------------------
rem OPTIONAL: path to your compiler (MinGW / w64devkit) if it is not in PATH
rem Example:  set "TOOLCHAIN=D:\w64devkit\bin"
rem ------------------------------------------------------------------
set "TOOLCHAIN="
if defined TOOLCHAIN set "PATH=%TOOLCHAIN%;%PATH%"

echo =======================================================
echo  Practical work 3, variant 15 - PID controller (as06720)
echo  Folder: %CD%
echo =======================================================

rem ---------- Find CMake ----------
set "CMAKE_EXE="
where cmake >nul 2>&1
if not errorlevel 1 set "CMAKE_EXE=cmake"
if not defined CMAKE_EXE if exist "C:\Program Files\CMake\bin\cmake.exe" set "CMAKE_EXE=C:\Program Files\CMake\bin\cmake.exe"
if not defined CMAKE_EXE (
    echo [ERROR] CMake not found. Install: winget install -e --id Kitware.CMake
    goto error
)
for %%I in ("!CMAKE_EXE!") do set "CTEST_EXE=%%~dpIctest.exe"
if not exist "!CTEST_EXE!" set "CTEST_EXE=ctest"
echo [INFO] CMake: !CMAKE_EXE!

rem ---------- Generator: Ninja, then MinGW Makefiles, then default (Visual Studio) ----------
set "GENERATOR="
where ninja >nul 2>&1
if not errorlevel 1 set "GENERATOR=Ninja"
if not defined GENERATOR (
    where mingw32-make >nul 2>&1
    if not errorlevel 1 set "GENERATOR=MinGW Makefiles"
)
if defined GENERATOR (
    echo [INFO] Generator: !GENERATOR!
) else (
    echo [INFO] Generator: CMake default ^(Visual Studio^)
)

rem ---------- Find Python and Doxygen ----------
set "PY="
where py >nul 2>&1
if not errorlevel 1 set "PY=py"
if not defined PY (
    where python >nul 2>&1
    if not errorlevel 1 set "PY=python"
)
set "DOXYGEN_EXE="
where doxygen >nul 2>&1
if not errorlevel 1 set "DOXYGEN_EXE=doxygen"
if not defined DOXYGEN_EXE if exist "C:\Program Files\doxygen\bin\doxygen.exe" set "DOXYGEN_EXE=C:\Program Files\doxygen\bin\doxygen.exe"

taskkill /F /IM as06720_task_03.exe /T >nul 2>&1
if exist build rmdir /s /q build

echo.
echo =======================================================
echo  [STEP 1/5] Configure and build (Google Test is downloaded by CMake)
echo =======================================================
if defined GENERATOR (
    "!CMAKE_EXE!" -S . -B build -G "!GENERATOR!" -DCMAKE_BUILD_TYPE=Release
) else (
    "!CMAKE_EXE!" -S . -B build
)
if errorlevel 1 (
    echo [ERROR] CMake configuration failed!
    goto error
)
"!CMAKE_EXE!" --build build --config Release
if errorlevel 1 (
    echo [ERROR] Build failed!
    goto error
)

set "EXE=build\src\as06720_task_03.exe"
if not exist "!EXE!" set "EXE=build\src\Release\as06720_task_03.exe"
if not exist "!EXE!" (
    echo [ERROR] as06720_task_03.exe not found after build.
    goto error
)

echo.
echo =======================================================
echo  [STEP 2/5] Unit tests (Google Test via ctest)
echo =======================================================
pushd build
"!CTEST_EXE!" -C Release --output-on-failure --output-junit ..\test_report.xml
set "TEST_RESULT=!errorlevel!"
popd
if not "!TEST_RESULT!"=="0" (
    echo [ERROR] Some tests failed! See test_report.xml
    goto error
)
echo [OK] All tests passed. JUnit report: test_report.xml

echo.
echo =======================================================
echo  [STEP 3/5] Simulation for the report (CSV tables in doc\data)
echo =======================================================
"!EXE!" --report > doc\report_output.txt
if errorlevel 1 (
    echo [ERROR] Simulation failed!
    goto error
)
type doc\report_output.txt

echo.
echo =======================================================
echo  [STEP 4/5] Graphs (Python/Matplotlib -> doc\images)
echo =======================================================
if defined PY (
    !PY! src\plot.py
    if errorlevel 1 echo [WARNING] Graphs were not generated.
) else (
    echo [WARNING] Python not found - graphs were not generated.
)

echo.
echo =======================================================
echo  [STEP 5/5] Doxygen documentation (doc\html)
echo =======================================================
if not defined DOXYGEN_EXE (
    echo [ERROR] Doxygen not found. Install: winget install -e --id DimitriVanHeesch.Doxygen
    goto error
)
if exist doc\html rmdir /s /q doc\html
"!DOXYGEN_EXE!" Doxyfile
if errorlevel 1 (
    echo [ERROR] Doxygen generation failed!
    goto error
)
echo [OK] Documentation: doc\html\index.html

echo.
echo =======================================================
echo  Execution finished successfully!
echo =======================================================
set "RUN_NOW=n"
set /p "RUN_NOW=Start interactive simulation now? [y/N]: "
if /i "!RUN_NOW!"=="y" (
    "!EXE!"
    if defined PY !PY! src\plot.py --show
)
pause
exit /b 0

:error
echo.
echo *** FAILED! See output above. ***
echo.
pause
exit /b 1
