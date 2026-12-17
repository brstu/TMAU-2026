@echo off
chcp 65001 > nul
cd /d "%~dp0"
setlocal EnableExtensions DisableDelayedExpansion

rem ==========================================================================
rem  Практическая работа №3 (Вариант 14, as06814)
rem  Одна команда: вопросы -> сборка -> тесты -> Doxygen -> CSV -> графики.
rem
rem  run_all.bat              интерактивный запуск с вопросами
rem  run_all.bat --auto       без вопросов, значения по умолчанию
rem  run_all.bat --coverage   без вопросов, с покрытием кода
rem ==========================================================================

set "SRC_DIR=src"
set "BUILD_DIR=build"
set "INTERACTIVE=1"
set "COVERAGE=0"
set "ERRORS=0"

rem --- Разбор аргументов -----------------------------------------------------
if "%~1"=="" goto :args_done
if /i "%~1"=="--auto" goto :arg_auto
if /i "%~1"=="--coverage" goto :arg_coverage
if /i "%~1"=="--auto-coverage" goto :arg_coverage

echo Использование: run_all.bat [--auto] [--coverage]
exit /b 1

:arg_auto
set "INTERACTIVE=0"
if /i "%~2"=="--coverage" set "COVERAGE=1"
goto :args_done

:arg_coverage
set "INTERACTIVE=0"
set "COVERAGE=1"
goto :args_done

:args_done

rem --- Значения по умолчанию -------------------------------------------------
set "PLANT=3"
set "MODE=1"
set "STEPS=120"
set "SETPOINT=5"
set "Y0=0"
set "DT=0.1"
set "KP=2"
set "KI=0.5"
set "KD=0.05"
set "UMIN=-10"
set "UMAX=10"
set "EPS=0.05"
set "HOLD=5"
set "OUT=custom_result.csv"

rem --- Интерактивные вопросы (до запуска внешних утилит) ---------------------
if "%INTERACTIVE%"=="1" goto :ask_params
goto :params_ready

:ask_params
echo ============================================================
echo   Практическая работа №3: ПИД-регулятор (Вариант 14)
echo   Enter — оставить значение в квадратных скобках.
echo ============================================================
echo.

set /p "ANS=Считать покрытие кода? [y/N]: "
if /i "%ANS%"=="y" set "COVERAGE=1"
if /i "%ANS%"=="yes" set "COVERAGE=1"
if "%ANS%"=="1" set "COVERAGE=1"

call :ask "3" "Объект (1=1.4, 2=2.8, 3=3.2)"
set "PLANT=%VALUE%"

call :ask "1" "Режим (1=A, 2=B)"
set "MODE=%VALUE%"
if /i "%MODE%"=="b" set "STEPS=500"
if "%MODE%"=="2" set "STEPS=500"

call :ask "%STEPS%" "Количество шагов"
set "STEPS=%VALUE%"

call :ask "5" "Уставка w"
set "SETPOINT=%VALUE%"

call :ask "0" "Начальное значение y0"
set "Y0=%VALUE%"

call :ask "0.1" "Шаг квантования dt"
set "DT=%VALUE%"

call :ask "2" "Коэффициент Kp"
set "KP=%VALUE%"

call :ask "0.5" "Коэффициент Ki"
set "KI=%VALUE%"

call :ask "0.05" "Коэффициент Kd"
set "KD=%VALUE%"

call :ask "-10" "Нижняя граница u_min"
set "UMIN=%VALUE%"

call :ask "10" "Верхняя граница u_max"
set "UMAX=%VALUE%"

call :ask "0.05" "Допуск epsilon для режима B"
set "EPS=%VALUE%"

call :ask "5" "Тактов удержания для режима B"
set "HOLD=%VALUE%"

:params_ready
set "CUSTOM_CSV=%OUT%"
if "%COVERAGE%"=="1" (
    set "BUILD_DIR=build_coverage"
    set "TOTAL_STEPS=6"
) else (
    set "TOTAL_STEPS=5"
)

rem --- Запоминаем системный Python до изменения PATH -------------------------
set "PYTHON_EXE="
for /f "delims=" %%P in ('where python 2^>nul') do (
    if not defined PYTHON_EXE set "PYTHON_EXE=%%P"
)

rem --- Поиск инструментов MSYS2 (g++, doxygen) -------------------------------
if not defined MSYS2_ROOT (
    for %%D in ("C:\msys64" "C:\msys2" "C:\saf\MSYS2" "%USERPROFILE%\msys64" "%LOCALAPPDATA%\msys64") do (
        if exist "%%~D\ucrt64\bin\g++.exe" set "MSYS2_ROOT=%%~D"
    )
)
if defined MSYS2_ROOT set "PATH=%MSYS2_ROOT%\ucrt64\bin;%PATH%"

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ОШИБКА] cmake не найден в PATH.
    if not defined NO_PAUSE pause
    exit /b 1
)

where g++ >nul 2>nul
if errorlevel 1 (
    echo [ОШИБКА] g++ не найден в PATH. Установите MSYS2.
    if not defined NO_PAUSE pause
    exit /b 1
)

if not exist "%SRC_DIR%\CMakeLists.txt" (
    echo [ОШИБКА] Файл %SRC_DIR%\CMakeLists.txt не найден.
    if not defined NO_PAUSE pause
    exit /b 1
)

if "%INTERACTIVE%"=="1" echo.
echo Сборка, тесты, документация и графики (ПР №3)
echo.

rem --- Чистая сборка ---------------------------------------------------------
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
mkdir "%BUILD_DIR%"

rem --- Шаг 1. Сборка ---------------------------------------------------------
echo [1/%TOTAL_STEPS%] Сборка...
cmake -S "%SRC_DIR%" -B "%BUILD_DIR%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DTMAU_ENABLE_COVERAGE=%COVERAGE% > "%BUILD_DIR%\build_log.txt" 2>&1
if errorlevel 1 (
    echo             ОШИБКА
    type "%BUILD_DIR%\build_log.txt"
    if not defined NO_PAUSE pause
    exit /b 1
)
cmake --build "%BUILD_DIR%" --parallel >> "%BUILD_DIR%\build_log.txt" 2>&1
if errorlevel 1 (
    echo             ОШИБКА
    type "%BUILD_DIR%\build_log.txt"
    if not defined NO_PAUSE pause
    exit /b 1
)
echo             OK

rem --- Шаг 2. Тесты ----------------------------------------------------------
echo [2/%TOTAL_STEPS%] Тесты...
pushd "%BUILD_DIR%"
set "TEST_COUNT=?"
for /f "tokens=3" %%C in ('ctest -N 2^>nul ^| findstr /c:"Total Tests:"') do set "TEST_COUNT=%%C"
ctest --output-on-failure > test_log.txt 2>&1
set "TEST_STATUS=%errorlevel%"
popd

if not "%TEST_STATUS%"=="0" (
    echo             ОШИБКА
    type "%BUILD_DIR%\test_log.txt"
    set "ERRORS=1"
) else (
    echo             OK - %TEST_COUNT% тестов
)

rem --- Шаг 3. Doxygen --------------------------------------------------------
echo [3/%TOTAL_STEPS%] Документация...
where doxygen >nul 2>nul
if errorlevel 1 (
    echo             ПРОПУСК: doxygen не найден
) else (
    if exist "Doxyfile" (
        doxygen Doxyfile > "%BUILD_DIR%\doxygen_log.txt" 2>&1
        if errorlevel 1 (
            echo             ОШИБКА
            type "%BUILD_DIR%\doxygen_log.txt"
            set "ERRORS=1"
        ) else (
            echo             OK
        )
    ) else (
        echo             ПРОПУСК: Doxyfile не найден
    )
)

rem --- Шаг 4. Данные ---------------------------------------------------------
echo [4/%TOTAL_STEPS%] Данные...
set "EXE=%BUILD_DIR%\task_03.exe"
set "DATA_STATUS=0"

if not exist "%EXE%" (
    echo             ОШИБКА: task_03.exe не найден
    set "DATA_STATUS=1"
) else (
    "%EXE%" --plant 3 --mode a --steps 120 --setpoint 5 --kp 2 --ki 0 --kd 0 --output tune_p.csv --no-table >nul
    if errorlevel 1 set "DATA_STATUS=1"

    "%EXE%" --plant 3 --mode a --steps 120 --setpoint 5 --kp 2 --ki 0.5 --kd 0 --output tune_pi.csv --no-table >nul
    if errorlevel 1 set "DATA_STATUS=1"

    "%EXE%" --plant 3 --mode a --steps 120 --setpoint 5 --kp 2 --ki 0.5 --kd 0.05 --output tune_pid.csv --no-table >nul
    if errorlevel 1 set "DATA_STATUS=1"

    "%EXE%" --plant 3 --mode a --steps 150 --setpoint 3 --kp 2 --ki 0.5 --kd 0.05 --output setpoint_3.csv --no-table >nul
    if errorlevel 1 set "DATA_STATUS=1"

    "%EXE%" --plant 3 --mode a --steps 150 --setpoint 5 --kp 2 --ki 0.5 --kd 0.05 --output setpoint_5.csv --no-table >nul
    if errorlevel 1 set "DATA_STATUS=1"

    "%EXE%" --plant 3 --mode a --steps 150 --setpoint 8 --kp 2 --ki 0.5 --kd 0.05 --output setpoint_8.csv --no-table >nul
    if errorlevel 1 set "DATA_STATUS=1"

    "%EXE%" --plant 1 --mode a --steps 60 --setpoint 1 --kp 2 --ki 0.5 --kd 0.05 --output model14_mode_a.csv --no-table >nul
    if errorlevel 1 set "DATA_STATUS=1"

    "%EXE%" --plant 2 --mode b --steps 500 --setpoint 1 --epsilon 0.05 --hold 5 --kp 0.5 --ki 2 --kd 0.1 --output model28_mode_b.csv --no-table >nul
    if errorlevel 1 set "DATA_STATUS=1"

    "%EXE%" --plant 3 --mode b --steps 500 --setpoint 5 --epsilon 0.05 --hold 5 --kp 2 --ki 0.5 --kd 0.05 --output model32_mode_b.csv --no-table >nul
    if errorlevel 1 set "DATA_STATUS=1"

    "%EXE%" --plant %PLANT% --mode %MODE% --steps %STEPS% --setpoint %SETPOINT% --initial %Y0% --dt %DT% --kp %KP% --ki %KI% --kd %KD% --u-min %UMIN% --u-max %UMAX% --epsilon %EPS% --hold %HOLD% --output "%CUSTOM_CSV%" --no-table > "%BUILD_DIR%\custom_run_log.txt" 2>&1
    if errorlevel 1 set "DATA_STATUS=1"
)

if "%DATA_STATUS%"=="0" (
    echo             OK
) else (
    echo             ОШИБКА
    set "ERRORS=1"
)

rem --- Шаг 5. Графики --------------------------------------------------------
echo [5/%TOTAL_STEPS%] Графики...
set "PLOT_STATUS=1"
if not defined PYTHON_EXE (
    echo             ПРОПУСК: python не найден
) else (
    "%PYTHON_EXE%" plot_results.py >nul 2>&1
    if errorlevel 1 (
        echo             ОШИБКА: проверьте matplotlib
        set "ERRORS=1"
    ) else (
        echo             OK
        set "PLOT_STATUS=0"
    )
)

rem --- Шаг 6. Покрытие (опционально) -----------------------------------------
if "%COVERAGE%"=="1" (
    echo [6/%TOTAL_STEPS%] Покрытие...
    if not defined PYTHON_EXE (
        echo             ПРОПУСК: python не найден
    ) else (
        "%PYTHON_EXE%" -m gcovr --version >nul 2>nul
        if errorlevel 1 (
            echo             ПРОПУСК: gcovr не установлен
        ) else (
            "%PYTHON_EXE%" -m gcovr --root . --filter "src/" --exclude ".*main\.cpp" --exclude-unreachable-branches --html-details doc/coverage.html --txt doc/coverage.txt "%BUILD_DIR%"
            if errorlevel 1 (
                echo             ОШИБКА
                set "ERRORS=1"
            ) else (
                echo             OK
            )
        )
    )
)

rem --- Открываем графики после работы ----------------------------------------
if "%PLOT_STATUS%"=="0" if not defined NO_OPEN (
    start "" "doc\img\tuning_stages.png"
    start "" "doc\img\setpoints_comparison.png"
    start "" "doc\img\models_comparison.png"
    start "" "doc\img\models_overlay.png"
    if exist "doc\img\custom_result.png" start "" "doc\img\custom_result.png"
)

echo.
if "%ERRORS%"=="0" (
    echo Готово.
) else (
    echo Завершено с ошибками — смотрите сообщения выше.
)
echo Отчёт: doc\readme.md   Документация: doc\html\index.html
echo Свой запуск: %CUSTOM_CSV%

if not defined NO_PAUSE pause
endlocal
exit /b 0

rem --- Вспомогательная функция ввода значения с умолчанием -------------------
:ask
set "DEFAULT=%~1"
set "PROMPT=%~2"
set "VALUE="
set /p "VALUE=%PROMPT% [%DEFAULT%]: "
if not defined VALUE set "VALUE=%DEFAULT%"
exit /b
