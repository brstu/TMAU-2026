@echo off
title task_03 - build, tests, Doxygen, run
chcp 65001 >nul
setlocal
cd /d "%~dp0"

where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo.
    echo  *** CMake not found in PATH! ***
    echo  Install: winget install -e --id Kitware.CMake
    echo.
    pause
    exit /b 1
)

set "GENERATOR="
set "COV_FLAGS="
where g++ >nul 2>nul
if %errorlevel% neq 0 goto use_default_gen
where mingw32-make >nul 2>nul
if %errorlevel% neq 0 goto use_default_gen
set GENERATOR=-G "MinGW Makefiles"
set COV_FLAGS=-DCMAKE_CXX_FLAGS="-g -O0 --coverage"
echo Toolchain: MinGW GCC - tests will be built with gcov coverage flags
goto toolchain_ok
:use_default_gen
echo Toolchain: default generator (e.g. Visual Studio).
echo g++ or mingw32-make not found in PATH - gcov coverage will be SKIPPED.
:toolchain_ok

echo =======================================
echo  [STEP 1/5] Configure + build
echo =======================================
cmake -S . -B build %GENERATOR% %COV_FLAGS%
if errorlevel 1 goto error

cmake --build build --config Release
if errorlevel 1 goto error

echo.
echo =======================================
echo  [STEP 2/5] Unit tests (Google Test + ctest)
echo =======================================
pushd build
ctest -C Release --output-on-failure -V > ..\test_report.txt 2>&1
set "RESULT=%errorlevel%"
popd
type test_report.txt | findstr /R /C:"\[ *RUN *\]" /C:"\[ *OK *\]" /C:"FAILED" /C:"tests passed"
if not "%RESULT%"=="0" goto error

echo.
echo =======================================
echo  [STEP 3/5] Coverage report (gcovr)
echo =======================================
if not defined COV_FLAGS goto cov_no_gcc
pushd ..
python -m gcovr -r . --filter ".*task_03/src/" --exclude ".*main[.]cpp" --print-summary task_03/build > task_03\coverage_report.txt
popd
type coverage_report.txt
goto cov_done
:cov_no_gcc
echo  Skipped: build not GCC, no gcov files.
:cov_done

echo.
echo =======================================
echo  [STEP 4/5] Doxygen docs -^> doc\html
echo =======================================
where doxygen >nul 2>nul
if %errorlevel% neq 0 (
    echo  *** doxygen not found in PATH! Install: winget install -e --id DimitriVanHeesch.Doxygen
    goto error
)
doxygen Doxyfile
if errorlevel 1 goto error
echo  Docs: doc\html\index.html

echo.
echo =======================================
echo  [STEP 5/5] Run the program
echo =======================================
if exist build\src\Release\tmau_task_03.exe (
    cd build\src\Release
) else (
    cd build\src
)
tmau_task_03.exe
cd /d "%~dp0"

echo.
echo  All steps finished! Reports: test_report.txt, coverage_report.txt, doc\html
echo.
pause
exit /b 0

:error
cd /d "%~dp0"
echo.
echo [ERROR] *** FAILED! See output above. ***
echo.
pause
exit /b 1