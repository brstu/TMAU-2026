@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

set "EXE=%~dp0build\src\Release\as06805_task_03.exe"
if not exist "%EXE%" (
    echo [ERROR] Программа не собрана. Сначала запустите run_all.bat.
    pause
    exit /b 1
)

"%EXE%"
