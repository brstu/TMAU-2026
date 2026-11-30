@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "PATH=%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\Wbem;C:\Program Files\CMake\bin;C:\Program Files\doxygen\bin;%PATH%"

for %%I in ("%~dp0.") do set "work_dir=%%~fI"
pushd "%work_dir%" || exit /b 1

echo =======================================
echo [STEP 1/3] Compiling and Testing...
echo =======================================

set "out_dir=%work_dir%\build"
if not exist "%out_dir%" mkdir "%out_dir%"

cmake -S "%work_dir%" -B "%out_dir%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configure failed!
    popd
    exit /b %ERRORLEVEL%
)

cmake --build "%out_dir%"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    popd
    exit /b %ERRORLEVEL%
)

ctest --test-dir "%out_dir%" --output-on-failure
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
echo [STEP 3/3] Execution Finished Successfully!
echo =======================================
popd
exit /b 0
