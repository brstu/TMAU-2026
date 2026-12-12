@echo off
setlocal EnableExtensions EnableDelayedExpansion

cd /d "%~dp0"

echo [INFO] Searching for Visual Studio...

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"

if not exist "!VSWHERE!" (
    echo ERROR: Visual Studio Installer was not found.
    pause
    exit /b 1
)

set "VS_PATH="
set "VS_LINE="

for /f "usebackq tokens=*" %%V in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%V"

for /f "usebackq tokens=*" %%V in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property catalog_productLineVersion`) do set "VS_LINE=%%V"

if not defined VS_PATH (
    echo ERROR: Visual Studio with C++ tools not found.
    pause
    exit /b 1
)

echo [OK] Visual Studio: !VS_PATH!
echo [OK] Version: !VS_LINE!

echo.
echo [INFO] Searching for CMake...

set "CMAKE_EXE=!VS_PATH!\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

if not exist "!CMAKE_EXE!" (
    set "CMAKE_EXE="

    for /f "delims=" %%C in ('where cmake 2^>nul') do (
        if not defined CMAKE_EXE set "CMAKE_EXE=%%C"
    )
)

if not defined CMAKE_EXE (
    echo ERROR: CMake not found.
    echo Install C++ CMake tools for Windows in Visual Studio Installer.
    pause
    exit /b 1
)

echo [OK] CMake: !CMAKE_EXE!

set "GENERATOR="

if "!VS_LINE!"=="2022" set "GENERATOR=Visual Studio 17 2022"
if "!VS_LINE!"=="2019" set "GENERATOR=Visual Studio 16 2019"
if "!VS_LINE!"=="2017" set "GENERATOR=Visual Studio 15 2017"

if not defined GENERATOR (
    echo ERROR: Unsupported Visual Studio version: !VS_LINE!
    pause
    exit /b 1
)

echo [OK] Generator: !GENERATOR!

echo.
echo ==========================================
echo [1/4] CMake configure
echo ==========================================
echo.

"!CMAKE_EXE!" -S . -B build -G "!GENERATOR!" -A x64

if errorlevel 1 (
    echo ERROR: CMake configure failed.
    pause
    exit /b 1
)

echo.
echo ==========================================
echo [2/4] Building project
echo ==========================================
echo.

"!CMAKE_EXE!" --build build --config Release

if errorlevel 1 (
    echo ERROR: Build failed.
    pause
    exit /b 1
)

echo.
echo ==========================================
echo [3/4] Running tests
echo ==========================================
echo.

set "CTEST_EXE="

for %%I in ("!CMAKE_EXE!") do set "CMAKE_DIR=%%~dpI"

if exist "!CMAKE_DIR!ctest.exe" (
    set "CTEST_EXE=!CMAKE_DIR!ctest.exe"
)

if not defined CTEST_EXE (
    for /f "delims=" %%T in ('where ctest 2^>nul') do (
        if not defined CTEST_EXE set "CTEST_EXE=%%T"
    )
)

if not defined CTEST_EXE (
    echo ERROR: ctest.exe not found.
    echo Check Visual Studio C++ CMake tools installation.
    pause
    exit /b 1
)

echo [OK] CTest: !CTEST_EXE!
echo.

"!CTEST_EXE!" --test-dir build -C Release --output-on-failure

if errorlevel 1 (
    echo.
    echo ==========================================
    echo FAILURE: Some tests failed.
    echo ==========================================
    pause
    exit /b 1
)

echo.
echo ==========================================
echo [4/4] Generating Doxygen documentation
echo ==========================================
echo.

if not exist "Doxyfile" (
    echo ERROR: Doxyfile not found.
    pause
    exit /b 1
)

set "DOXYGEN_EXE="

for /f "delims=" %%D in ('where doxygen 2^>nul') do (
    if not defined DOXYGEN_EXE set "DOXYGEN_EXE=%%D"
)

if not defined DOXYGEN_EXE (
    echo ERROR: Doxygen not found.
    echo Install Doxygen and add its bin folder to PATH.
    pause
    exit /b 1
)

echo [OK] Doxygen: !DOXYGEN_EXE!
echo.

"!DOXYGEN_EXE!" Doxyfile

if errorlevel 1 (
    echo.
    echo ERROR: Doxygen documentation generation failed.
    pause
    exit /b 1
)

if not exist "doc\html\index.html" (
    echo.
    echo ERROR: Documentation index.html was not generated.
    echo Check OUTPUT_DIRECTORY and HTML_OUTPUT in Doxyfile.
    pause
    exit /b 1
)

echo.
echo [INFO] Opening HTML documentation in the default browser...
start "" "%CD%\doc\html\index.html"

echo.
echo ==========================================
echo BUILD AND DOCUMENTATION: SUCCESS
echo ==========================================
echo.
echo Build directory: build\
echo Documentation: doc\html\index.html
echo.

echo.
echo ==========================================
echo [5/5] Launching program
echo ==========================================
echo.

set "PROGRAM_EXE=%CD%\build\task_03.exe"

if not exist "!PROGRAM_EXE!" (
    echo ERROR: Program executable was not created at:
    echo !PROGRAM_EXE!
    echo Check the CMake build output above.
    pause
    exit /b 1
)

echo [OK] Program: !PROGRAM_EXE!
"!PROGRAM_EXE!"
if errorlevel 1 (
    echo WARNING: The program returned a non-zero exit code.
)

echo.
echo Program execution finished.

pause
endlocal
exit /b 0