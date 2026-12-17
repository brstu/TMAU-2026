@echo off
rem ============================================================
rem  Laboratory work 1, variant 7, group AS-68
rem  Build + run all simulations + Matplotlib plots
rem  Usage: build.bat [/nopause]
rem ============================================================
setlocal EnableDelayedExpansion
pushd "%~dp0"

set "NOPAUSE=0"
if /I "%~1"=="/nopause" set "NOPAUSE=1"
set "RESULT=0"

echo ============================================================
echo  Laboratory work 1 / variant 7
echo  Student: Martysiuk M. R., group AS-68
echo  Folder: %CD%
echo ============================================================

rem ---------- 1. Find CMake ----------
set "CMAKE_EXE="
where cmake >nul 2>&1
if not errorlevel 1 set "CMAKE_EXE=cmake"
if not defined CMAKE_EXE if exist "%ProgramFiles%\CMake\bin\cmake.exe" set "CMAKE_EXE=%ProgramFiles%\CMake\bin\cmake.exe"
if not defined CMAKE_EXE if exist "%ProgramFiles(x86)%\CMake\bin\cmake.exe" set "CMAKE_EXE=%ProgramFiles(x86)%\CMake\bin\cmake.exe"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VS_PATH="
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_PATH=%%I"
)
if not defined CMAKE_EXE if defined VS_PATH (
    if exist "!VS_PATH!\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "CMAKE_EXE=!VS_PATH!\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
)
if not defined CMAKE_EXE (
    echo [ERROR] CMake not found.
    echo         Install with: winget install Kitware.CMake
    set "RESULT=2"
    goto finish
)
echo [INFO] CMake: !CMAKE_EXE!

rem ---------- 2. Find C++ compiler ----------
set "GXX_FOUND="
where g++ >nul 2>&1
if not errorlevel 1 set "GXX_FOUND=1"
if not defined GXX_FOUND if not defined VS_PATH (
    echo [ERROR] No C++ compiler found.
    echo         Install Visual Studio with "Desktop development with C++"
    echo         or MinGW/w64devkit and add g++ to PATH.
    set "RESULT=2"
    goto finish
)
if defined GXX_FOUND (
    echo [INFO] Compiler: g++
) else (
    echo [INFO] Compiler: Visual Studio/MSVC
)

rem ---------- 3. Configure ----------
set "GEN_ARGS="
set "BUILD_TYPE_ARG="
if defined GXX_FOUND (
    set "BUILD_TYPE_ARG=-DCMAKE_BUILD_TYPE=Release"
    where ninja >nul 2>&1
    if not errorlevel 1 (
        set "GEN_ARGS=-G Ninja"
    ) else (
        set "GEN_ARGS=-G "MinGW Makefiles""
    )
)

echo.
echo ==== 1/4. Configure ====
if exist build rmdir /s /q build
"!CMAKE_EXE!" -S . -B build !GEN_ARGS! !BUILD_TYPE_ARG!
if errorlevel 1 (
    echo [ERROR] CMake configuration failed.
    set "RESULT=1"
    goto finish
)

echo.
echo ==== 2/4. Build ====
"!CMAKE_EXE!" --build build --config Release
if errorlevel 1 (
    echo [ERROR] Build failed.
    set "RESULT=1"
    goto finish
)

rem ---------- 4. Locate the executable ----------
set "EXE="
for %%P in (
    "build\ControlModels.exe"
    "build\Release\ControlModels.exe"
    "build\src\ControlModels.exe"
    "build\src\Release\ControlModels.exe"
    "build\bin\ControlModels.exe"
    "build\bin\Release\ControlModels.exe"
) do (
    if not defined EXE if exist "%%~P" set "EXE=%%~P"
)
if not defined EXE (
    echo [ERROR] ControlModels.exe not found after build.
    set "RESULT=1"
    goto finish
)
echo [INFO] Executable: !EXE!

echo.
echo ==== 3/4. Run all simulations ====
"!EXE!" --all --steps 30
if errorlevel 1 (
    echo [ERROR] Simulation failed.
    set "RESULT=1"
    goto finish
)

echo.
echo ==== 4/4. Build plots ====
set "PYTHON_EXE="
where py >nul 2>&1
if not errorlevel 1 (
    py -c "import sys" >nul 2>&1
    if not errorlevel 1 set "PYTHON_EXE=py"
)
if not defined PYTHON_EXE (
    where python >nul 2>&1
    if not errorlevel 1 (
        python -c "import sys" >nul 2>&1
        if not errorlevel 1 set "PYTHON_EXE=python"
    )
)
if not defined PYTHON_EXE (
    echo [WARNING] Python not found; plots were not generated.
    echo           Install Python 3 and Matplotlib: py -m pip install matplotlib
    set "RESULT=1"
    goto finish
)

"!PYTHON_EXE!" src\plot_results.py --no-show
if errorlevel 1 (
    echo [ERROR] Plot generation failed.
    echo         Install Matplotlib: !PYTHON_EXE! -m pip install matplotlib
    set "RESULT=1"
    goto finish
)

:finish
echo.
if "!RESULT!"=="0" (echo RESULT: OK) else (echo RESULT: FAILED, code !RESULT!)
popd
if "!NOPAUSE!"=="0" pause
exit /b !RESULT!
