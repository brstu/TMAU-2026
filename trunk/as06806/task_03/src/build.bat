@echo off
setlocal EnableExtensions

cd /d "%~dp0"

if not exist build_app mkdir build_app
cmake -S .. -B build_app -DTMAU_BUILD_TESTS=OFF
if errorlevel 1 goto error

cmake --build build_app --config Release
if errorlevel 1 goto error

set "APP_EXE="
if exist "build_app\src\task_03.exe" set "APP_EXE=build_app\src\task_03.exe"
if exist "build_app\src\Release\task_03.exe" set "APP_EXE=build_app\src\Release\task_03.exe"
if exist "build_app\src\Debug\task_03.exe" set "APP_EXE=build_app\src\Debug\task_03.exe"
if not defined APP_EXE (
    echo [ERROR] task_03.exe not found!
    goto error
)

"%APP_EXE%" --csv pid_result.csv
if errorlevel 1 goto error

where py >nul 2>&1
if not errorlevel 1 (
    py visualise.py pid_result.csv
) else (
    python visualise.py pid_result.csv
)
exit /b 0

:error
echo [ERROR] Build or execution failed!
pause
exit /b 1
