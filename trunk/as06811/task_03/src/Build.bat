@echo off
setlocal enabledelayedexpansion

set "SRC_DIR=%~dp0"
if "%SRC_DIR:~-1%"=="\" set "SRC_DIR=%SRC_DIR:~0,-1%"
for %%I in ("%SRC_DIR%\..") do set "PROJECT_ROOT=%%~fI"
set "STAGING_DIR=%TEMP%\tmau_as06811_cli"

where cmake >nul 2>&1
if errorlevel 1 (
    echo [ERROR] CMake not found in PATH.
    exit /b 1
)

if not exist "%STAGING_DIR%" mkdir "%STAGING_DIR%"
robocopy "%PROJECT_ROOT%\src" "%STAGING_DIR%\src" /MIR /NFL /NDL /NJH /NJS >nul
copy /y "%PROJECT_ROOT%\CMakeLists.txt" "%STAGING_DIR%\CMakeLists.txt" >nul

set "GEN_FLAGS="
where g++ >nul 2>&1
if not errorlevel 1 (
    where ninja >nul 2>&1
    if not errorlevel 1 (
        set "GEN_FLAGS=-G Ninja"
    ) else (
        set "GEN_FLAGS=-G "MinGW Makefiles""
    )
)

if not exist "%STAGING_DIR%\build\CMakeCache.txt" (
    cmake -S "%STAGING_DIR%" -B "%STAGING_DIR%\build" %GEN_FLAGS% -DBUILD_TESTING=OFF
    if errorlevel 1 exit /b 1
)

cmake --build "%STAGING_DIR%\build" --config Release -j 4
if errorlevel 1 exit /b 1

set "APP_EXE="
if exist "%STAGING_DIR%\build\pid_v10_app.exe" set "APP_EXE=%STAGING_DIR%\build\pid_v10_app.exe"
if exist "%STAGING_DIR%\build\Release\pid_v10_app.exe" set "APP_EXE=%STAGING_DIR%\build\Release\pid_v10_app.exe"
if not defined APP_EXE (
    echo [ERROR] Не найден pid_v10_app.exe после сборки.
    exit /b 1
)

set "IMG_DIR=%PROJECT_ROOT%\doc\img"
if not exist "%IMG_DIR%" mkdir "%IMG_DIR%"

cd /d "%SRC_DIR%"
"%APP_EXE%" --export-csv "%IMG_DIR%\pid_result.csv"
if errorlevel 1 (
    pause
    exit /b 1
)

set "PY_CMD="
where py >nul 2>&1
if not errorlevel 1 (
    py -c "import matplotlib" >nul 2>&1
    if not errorlevel 1 set "PY_CMD=py"
)
if not defined PY_CMD (
    where python >nul 2>&1
    if not errorlevel 1 (
        python -c "import matplotlib" >nul 2>&1
        if not errorlevel 1 set "PY_CMD=python"
    )
)
if not defined PY_CMD (
    echo [ERROR] Python matplotlib not found. Install it: pip install matplotlib
    pause
    exit /b 1
)

%PY_CMD% build_report_charts.py
if errorlevel 1 (
    pause
    exit /b 1
)

%PY_CMD% plot_trace.py "%IMG_DIR%\pid_result.csv"
if errorlevel 1 (
    pause
    exit /b 1
)
