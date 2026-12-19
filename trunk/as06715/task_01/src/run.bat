@echo off
setlocal EnableExtensions

chcp 65001 >nul
title Variant 21

pushd "%~dp0"
if errorlevel 1 goto :path_error
set "PUSHD_OK=1"
set "SOURCE_DIR=%CD%"
set "BUILD_DIR=%SOURCE_DIR%\build"
set "PROGRAM="
set "EXIT_CODE=1"

echo.
echo ================================================
echo             VARIANT 21 - SIMULATION
echo ================================================
echo.
echo Source folder: "%SOURCE_DIR%"
echo Build folder:  "%BUILD_DIR%"
echo The executable will remain inside the build folder.
echo CSV and graph files will be saved directly in src.
echo.

where cmake >nul 2>nul
if errorlevel 1 (
    echo ERROR: CMake was not found. Install CMake and add it to PATH.
    goto :finish
)

echo [1/3] Cleaning the previous build...
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
if exist "%BUILD_DIR%" (
    echo ERROR: Could not remove the previous build folder.
    goto :finish
)

echo.
echo [2/3] Configuring the project with CMake...
cmake -S "%SOURCE_DIR%" -B "%BUILD_DIR%"
if errorlevel 1 (
    echo ERROR: CMake configuration failed. Check that a C++ compiler is installed.
    goto :finish
)

echo.
echo Building the program...
cmake --build "%BUILD_DIR%" --config Release --parallel
if errorlevel 1 (
    echo ERROR: Compilation failed.
    goto :finish
)

if exist "%BUILD_DIR%\Release\variant21.exe" set "PROGRAM=%BUILD_DIR%\Release\variant21.exe"
if not defined PROGRAM if exist "%BUILD_DIR%\variant21.exe" set "PROGRAM=%BUILD_DIR%\variant21.exe"
if not defined PROGRAM if exist "%BUILD_DIR%\Debug\variant21.exe" set "PROGRAM=%BUILD_DIR%\Debug\variant21.exe"
if not defined PROGRAM (
    echo ERROR: variant21.exe was not found inside the build folder.
    goto :finish
)

echo.
echo Executable: "%PROGRAM%"
echo Checking Python and Matplotlib...
set "PYTHON_COMMAND="
where py >nul 2>nul
if not errorlevel 1 (
    py -3 --version >nul 2>nul
    if not errorlevel 1 set "PYTHON_COMMAND=py -3"
)
if not defined PYTHON_COMMAND (
    where python >nul 2>nul
    if not errorlevel 1 (
        python --version >nul 2>nul
        if not errorlevel 1 set "PYTHON_COMMAND=python"
    )
)
if not defined PYTHON_COMMAND (
    echo ERROR: Python 3 was not found. Install Python and enable Add Python to PATH.
    goto :finish
)

%PYTHON_COMMAND% -c "import matplotlib" >nul 2>nul
if errorlevel 1 (
    echo Matplotlib was not found. Installing it now...
    %PYTHON_COMMAND% -m pip install --user matplotlib
    if errorlevel 1 (
        echo ERROR: Matplotlib installation failed.
        echo Run manually: %PYTHON_COMMAND% -m pip install --user matplotlib
        goto :finish
    )
)

echo.
echo [3/3] Starting the simulation...
echo.
rem The working directory is src, so CSV and PNG files are saved here.
"%PROGRAM%"
if errorlevel 1 (
    echo.
    echo ERROR: The simulation program returned an error.
    goto :finish
)

set "EXIT_CODE=0"
echo.
echo ================================================
echo Finished. CSV and graph files are in the src folder.
echo The executable is inside the build folder.
echo ================================================
goto :finish

:path_error
echo ERROR: Could not open the folder containing this run.bat file.
goto :finish

:finish
echo.
if "%EXIT_CODE%"=="0" (
    echo Press any key to close this window.
) else (
    echo The process failed. Read the error message above.
    echo Press any key to close this window.
)
if defined PUSHD_OK popd
pause >nul
endlocal & exit /b %EXIT_CODE%
