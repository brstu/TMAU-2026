@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "EXE=%~dp0build\src\Release\as06805_task_03.exe"
if not exist "%EXE%" (
    echo [ERROR] Program is not built. Run run_all.bat first.
    pause
    exit /b 1
)

"%EXE%"
