@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "PATH=%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\Wbem;C:\Program Files\CMake\bin;C:\Program Files\doxygen\bin;%PATH%"

for %%I in ("%~dp0.") do set "proj_dir=%%~fI"
pushd "%proj_dir%" || exit /b 1

echo =======================================
echo [STEP 1/3] Compiling and Testing...
echo =======================================

set "build_dir=%proj_dir%\build"
if not exist "%build_dir%" mkdir "%build_dir%"

cmake -S "%proj_dir%" -B "%build_dir%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    popd
    exit /b %ERRORLEVEL%
)

cmake --build "%build_dir%"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    popd
    exit /b %ERRORLEVEL%
)

ctest --test-dir "%build_dir%" --output-on-failure
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Unit tests failed!
    popd
    exit /b %ERRORLEVEL%
)

echo =======================================
echo [STEP 2/3] Generating Doxygen Docs...
echo =======================================

where doxygen.exe >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] doxygen.exe not found in PATH!
    popd
    exit /b 1
)

doxygen Doxyfile
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Doxygen generation failed!
    popd
    exit /b %ERRORLEVEL%
)

echo =======================================
echo [STEP 3/3] Starting Interactive Simulation...
echo =======================================

"%build_dir%\src\task03.exe"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Application exited with error!
    popd
    exit /b %ERRORLEVEL%
)

popd
exit /b 0
