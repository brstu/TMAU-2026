@echo off
setlocal enabledelayedexpansion
chcp 65001 >nul

set "PROJECT_ROOT=%~dp0"
if "%PROJECT_ROOT:~-1%"=="\" set "PROJECT_ROOT=%PROJECT_ROOT:~0,-1%"
set "STAGING_DIR=%TEMP%\tmau_as06811_task03"
set "BIN_OUT=%PROJECT_ROOT%\out"

where cmake >nul 2>&1
if errorlevel 1 (
    echo [ERROR] CMake не найден в PATH.
    exit /b 1
)

echo ==================================================
echo  [1/3] Синхронизация исходников и сборка
echo ==================================================
if not exist "%STAGING_DIR%" mkdir "%STAGING_DIR%"
robocopy "%PROJECT_ROOT%\src" "%STAGING_DIR%\src" /MIR /NFL /NDL /NJH /NJS >nul
robocopy "%PROJECT_ROOT%\test" "%STAGING_DIR%\test" /MIR /NFL /NDL /NJH /NJS >nul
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

cmake -S "%STAGING_DIR%" -B "%STAGING_DIR%\build" %GEN_FLAGS% -DBUILD_TESTING=ON
if errorlevel 1 exit /b 1

cmake --build "%STAGING_DIR%\build" --config Release -j 4
if errorlevel 1 exit /b 1

echo ==================================================
echo  [2/3] Запуск модульных тестов Google Test
echo ==================================================
ctest --test-dir "%STAGING_DIR%\build" -C Release --output-on-failure
if errorlevel 1 exit /b 1

if not exist "%BIN_OUT%" mkdir "%BIN_OUT%"
for %%F in (pid_v10_app.exe pid_v10_tests.exe) do (
    if exist "%STAGING_DIR%\build\%%F" copy /y "%STAGING_DIR%\build\%%F" "%BIN_OUT%\%%F" >nul
    if exist "%STAGING_DIR%\build\Release\%%F" copy /y "%STAGING_DIR%\build\Release\%%F" "%BIN_OUT%\%%F" >nul
)

echo ==================================================
echo  [3/3] Генерация графиков (doc\img) и Doxygen
echo ==================================================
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
if defined PY_CMD (
    %PY_CMD% "%PROJECT_ROOT%\src\build_report_charts.py"
) else (
    echo [INFO] Python matplotlib не найден — графики doc\img не обновлены.
)

where doxygen >nul 2>&1
if not errorlevel 1 (
    pushd "%PROJECT_ROOT%"
    doxygen Doxyfile
    popd
) else (
    echo [INFO] Doxygen не найден — шаг генерации HTML-документации пропущен.
)

echo.
echo Готово. Графики сохранены в doc\img\. Для интерактивного запуска выполните src\Build.bat.
pause
