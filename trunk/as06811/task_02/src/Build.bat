@echo off
setlocal EnableExtensions EnableDelayedExpansion

cd /d "%~dp0"

set "ORIG_SRC_DIR=%CD%"
for %%I in ("%CD%\..") do set "PROJ_ROOT=%%~fI"
set "WORK_ROOT=%PROJ_ROOT%"

set "PY=py"
where py >nul 2>&1
if errorlevel 1 set "PY=python"

%PY% -c "import os,sys; p=os.path.abspath('..'); sys.exit(0 if all(32 < ord(c) < 128 for c in p) else 1)" >nul 2>&1
if errorlevel 1 (
    set "WORK_ROOT=%TEMP%\tmau_as06811_task02_app"
    echo [!] Non-ASCII or spaces in path; building in !WORK_ROOT!
    if exist "!WORK_ROOT!" rmdir /s /q "!WORK_ROOT!"
    mkdir "!WORK_ROOT!"
    robocopy "%PROJ_ROOT%" "!WORK_ROOT!" /E /XD build build_app report _deps doc .git .vs .vscode >nul
)

set "BUILD_DIR=!WORK_ROOT!\build_app"
if exist "!BUILD_DIR!" rmdir /s /q "!BUILD_DIR!"

echo ========================================
echo       CONFIGURE PROJECT
echo ========================================
cmake -S "!WORK_ROOT!" -B "!BUILD_DIR!" -DTMAU_BUILD_TESTS=OFF -DTMAU_ENABLE_COVERAGE=OFF
if errorlevel 1 goto error

echo.
echo ========================================
echo       BUILD PROJECT
echo ========================================
cmake --build "!BUILD_DIR!" --target task_02_as06811 --config Release
if errorlevel 1 goto error

echo.
echo ========================================
echo       RUN PROGRAM
echo ========================================
set "EXE="
if exist "!BUILD_DIR!\src\Release\task_02.exe" set "EXE=!BUILD_DIR!\src\Release\task_02.exe"
if exist "!BUILD_DIR!\src\Debug\task_02.exe" set "EXE=!BUILD_DIR!\src\Debug\task_02.exe"
if exist "!BUILD_DIR!\src\task_02.exe" set "EXE=!BUILD_DIR!\src\task_02.exe"
if not defined EXE (
    echo Error: task_02.exe not found.
    goto error
)

cd /d "%ORIG_SRC_DIR%"
"!EXE!"
if errorlevel 1 goto error

if not exist "result.csv" (
    echo.
    echo Simulation skipped or result.csv was not created.
    pause
    exit /b 0
)

echo.
echo ========================================
echo       VISUALISATION
echo ========================================
%PY% -c "import matplotlib" >nul 2>&1
if errorlevel 1 (
    echo Installing matplotlib...
    %PY% -m pip install matplotlib
    if errorlevel 1 goto error
)
%PY% Graph.py result.csv
if errorlevel 1 goto error

echo.
echo Done.
pause
exit /b 0

:error
cd /d "%ORIG_SRC_DIR%"
echo.
echo Build or run error.
pause
exit /b 1
