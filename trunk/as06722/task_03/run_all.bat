@echo off
rem =====================================================================
rem  Лабораторная работа №3 (вариант 14).
rem  Сборка -> тесты -> Doxygen -> демонстрационные прогоны -> графики.
rem =====================================================================
chcp 65001 >nul
cd /d "%~dp0"

set "ROOT=%CD%"
set "BUILD=%ROOT%\build"

echo ============================================================
echo  ЛР №3: ПИД-регулятор, тесты, Doxygen и графики
echo ============================================================
echo  Каталог проекта: %ROOT%
echo.

echo [1/5] Конфигурация проекта...
cmake -S "%ROOT%" -B "%BUILD%" -DCMAKE_BUILD_TYPE=Debug
if errorlevel 1 goto :fail

echo.
echo [2/5] Сборка проекта...
cmake --build "%BUILD%" --config Debug --parallel
if errorlevel 1 goto :fail

echo.
echo [3/5] Модульные тесты (Google Test / CTest)...
ctest --test-dir "%BUILD%" -C Debug --output-on-failure
if errorlevel 1 goto :fail

echo.
echo [4/5] Генерация документации Doxygen...
call :doxygen
if errorlevel 1 goto :fail

echo.
echo [5/5] Демонстрационные прогоны и графики...
set "APP=%BUILD%\src\Debug\as06722_task03.exe"
if not exist "%APP%" set "APP=%BUILD%\src\Release\as06722_task03.exe"
if not exist "%APP%" set "APP=%BUILD%\src\as06722_task03.exe"
if not exist "%APP%" (
    echo ОШИБКА: не найден as06722_task03.exe
    goto :fail
)
"%APP%" --examples --no-plot
if errorlevel 1 goto :fail

where py >nul 2>nul
if errorlevel 1 (
    python "%ROOT%\src\plot_results.py" --examples
) else (
    py -3 "%ROOT%\src\plot_results.py" --examples
)
if errorlevel 1 (
    echo ВНИМАНИЕ: графики не построены. Проверьте Python и matplotlib.
)

echo.
echo ============================================================
echo  Готово!
echo  Отчёт:      %ROOT%\doc\readme.md
echo  Документация: %ROOT%\doc\html\index.html
echo  Графики:    %ROOT%\doc\figures
echo ============================================================
pause
exit /b 0

rem =====================================================================
:doxygen
set "DOXYGEN="
if defined DOXYGEN_EXE if exist "%DOXYGEN_EXE%" set "DOXYGEN=%DOXYGEN_EXE%"
if not defined DOXYGEN for /f "delims=" %%D in ('where doxygen.exe 2^>nul') do set "DOXYGEN=%%D"
if not defined DOXYGEN if exist "%ProgramFiles%\doxygen\bin\doxygen.exe" set "DOXYGEN=%ProgramFiles%\doxygen\bin\doxygen.exe"
if not defined DOXYGEN if exist "%ROOT%\tools\doxygen\doxygen.exe" set "DOXYGEN=%ROOT%\tools\doxygen\doxygen.exe"

if not defined DOXYGEN (
    echo ВНИМАНИЕ: Doxygen не найден - шаг документации пропущен.
    echo Установите Doxygen или задайте переменную DOXYGEN_EXE.
    exit /b 0
)

"%DOXYGEN%" Doxyfile
if errorlevel 1 (
    echo ОШИБКА: Doxygen завершился с ошибкой.
    exit /b 1
)
echo Документация создана: %ROOT%\doc\html\index.html
exit /b 0

:fail
echo.
echo ============================================================
echo  ОШИБКА: выполнение остановлено.
echo ============================================================
pause
exit /b 1
