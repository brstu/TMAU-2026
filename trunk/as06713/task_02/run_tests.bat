@echo off
setlocal EnableExtensions DisableDelayedExpansion
chcp 65001 >nul
pushd "%~dp0" || exit /b 1
set "LAB=%CD%"
set "CACHE=%TEMP%\TMAU_06713_python_v1"
set "PATH=%SystemRoot%\System32;%SystemRoot%;%CACHE%\gcc\bin"
set "PYTHONHOME="
set "PYTHONPATH="
set "PYTHONUTF8=1"
set "PYTHONIOENCODING=utf-8"
set "MPLCONFIGDIR=%CACHE%\matplotlib"
set "TCL_LIBRARY=%CACHE%\python\tcl\tcl8.6"
set "TK_LIBRARY=%CACHE%\python\tcl\tk8.6"
echo.
echo    Лабораторная работа 2. Вариант 20
echo    Модульные тесты и графики моделей
echo.
if not exist "%CACHE%" mkdir "%CACHE%" || goto failed
set "KIT=%LAB%\tools\kit.tar.gz"
if not exist "%KIT%" set "KIT=%CACHE%\kit.tar.gz"
set "PYKIT=%LAB%\tools\python.tar.gz"
if not exist "%PYKIT%" set "PYKIT=%CACHE%\python.tar.gz"
if not exist "%CACHE%\kit.ready" (
    echo Подготовка компилятора. Это выполняется один раз...
    "%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%LAB%\tools\bootstrap.ps1" -Name kit.tar.gz -Destination "%KIT%" || goto failed
    tar -xzf "%KIT%" -C "%CACHE%" || goto failed
    echo ok>"%CACHE%\kit.ready"
)
if not exist "%CACHE%\python.ready" (
    echo Подготовка Python и Matplotlib. Это выполняется один раз...
    "%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%LAB%\tools\bootstrap.ps1" -Name python.tar.gz -Destination "%PYKIT%" || goto failed
    tar -xzf "%PYKIT%" -C "%CACHE%" || goto failed
    echo ok>"%CACHE%\python.ready"
)
"%CACHE%\python\python.exe" -s "%LAB%\tools\run.py" "%LAB%" "%CACHE%" %*
set "RC=%errorlevel%"
if /I not "%~1"=="--check" pause
popd
exit /b %RC%

:failed
echo Не удалось подготовить комплект. Распакуйте весь архив в доступную для записи папку.
if /I not "%~1"=="--check" pause
popd
exit /b 1
