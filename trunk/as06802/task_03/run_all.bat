@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "PATH=%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\Wbem;C:\Program Files\CMake\bin;C:\Program Files\doxygen\bin;%PATH%"

for %%I in ("%~dp0.") do set "root_path=%%~fI"
pushd "%root_path%" || exit /b 1

echo =======================================
echo [STEP 1/3] Compiling and Testing...
echo =======================================

set "build_path=%root_path%\build"
if not exist "%build_path%" mkdir "%build_path%"

cmake -S "%root_path%" -B "%build_path%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configure failed!
    popd
    exit /b %ERRORLEVEL%
)

cmake --build "%build_path%"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    popd
    exit /b %ERRORLEVEL%
)

ctest --test-dir "%build_path%" --output-on-failure
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Tests failed!
    popd
    exit /b %ERRORLEVEL%
)

echo =======================================
echo [STEP 2/3] Generating Doxygen Docs...
echo =======================================

where doxygen.exe >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] doxygen.exe not found!
    popd
    exit /b 1
)

doxygen Doxyfile
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Doxygen failed!
    popd
    exit /b %ERRORLEVEL%
)

echo =======================================
echo [STEP 3/3] Starting Interactive Simulation...
echo =======================================

"%build_path%\src\task03.exe"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Application exited with error!
    popd
    exit /b %ERRORLEVEL%
)

popd
exit /b 0