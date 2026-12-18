@echo off
setlocal EnableExtensions

REM ====================================================================
REM  run_all.bat - Lab 3: build, unit tests, Doxygen docs, demo + plots.
REM  Run from anywhere: the script switches to its own folder (task_03).
REM ====================================================================

REM --- Settings: edit to match your machine --------------------------
REM Folder with g++ (MinGW / w64devkit). Leave empty if g++ is already in PATH.
set "MINGW_BIN=D:\qw\w64devkit\bin"
REM CMake generator: "MinGW Makefiles" or "Ninja"
set "GENERATOR=MinGW Makefiles"
REM -------------------------------------------------------------------

cd /d "%~dp0"
if defined MINGW_BIN if exist "%MINGW_BIN%" set "PATH=%MINGW_BIN%;%PATH%"

echo =======================================
echo  [STEP 1/4] Configuring and building...
echo =======================================
if not exist build mkdir build
cmake -S . -B build -G "%GENERATOR%" -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    goto :fail
)
cmake --build build
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    goto :fail
)

echo.
echo =======================================
echo  [STEP 2/4] Running unit tests (Google Test)...
echo =======================================
pushd build
ctest --output-on-failure -V
set "TEST_RC=%ERRORLEVEL%"
popd
if %TEST_RC% NEQ 0 (
    echo [ERROR] Some tests failed!
    goto :fail
)

echo.
echo =======================================
echo  [STEP 3/4] Generating Doxygen documentation...
echo =======================================
where doxygen >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [WARNING] doxygen not found in PATH - skipping. Install it from https://www.doxygen.nl/
) else (
    doxygen Doxyfile
    if %ERRORLEVEL% NEQ 0 (
        echo [ERROR] Doxygen generation failed!
        goto :fail
    )
    REM GitHub Pages must not run the site through Jekyll
    type nul > doc\html\.nojekyll
    echo Documentation: doc\html\index.html
)

echo.
echo =======================================
echo  [STEP 4/4] Interactive simulation - you choose the parameters
echo =======================================
if not exist doc\results mkdir doc\results
if not exist doc\images mkdir doc\images
echo After the run the plot window opens by itself (close it to continue).
echo.
build\PidControl.exe
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Simulation failed!
    goto :fail
)

where py >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [WARNING] Python launcher "py" not found - plots skipped. Needs: python, matplotlib.
    goto :done
)
echo.
set "REGEN="
set /p REGEN=Regenerate all report graphs? [y/N]: 
if /i "%REGEN%"=="y" py src\plot.py --exe build\PidControl.exe --root .

:done
echo.
echo =======================================
echo  Execution finished successfully!
echo =======================================
pause
exit /b 0

:fail
echo.
echo =======================================
echo  FAILED - see messages above.
echo =======================================
pause
exit /b 1
