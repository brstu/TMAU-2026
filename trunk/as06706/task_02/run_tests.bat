@echo off
rem =====================================================================
rem  Лабораторная работа №2 (вариант 2).
rem  Сборка, модульные тесты Google Test и отчёт о покрытии
rem  (OpenCppCoverage для MSVC или gcovr для MinGW).
rem =====================================================================
chcp 65001 >nul
cd /d "%~dp0"

set "ROOT=%CD%"
set "BUILD=%ROOT%\build"

echo ============================================================
echo  ЛР №2: сборка, модульные тесты и анализ покрытия
echo ============================================================
echo  Каталог проекта: %ROOT%
echo.

echo [1/3] Конфигурация проекта...
cmake -S "%ROOT%" -B "%BUILD%" -DCMAKE_BUILD_TYPE=Debug
if errorlevel 1 goto :fail

echo.
echo [2/3] Сборка проекта...
cmake --build "%BUILD%" --config Debug --parallel
if errorlevel 1 goto :fail

echo.
echo [3/3] Запуск модульных тестов (Google Test / CTest)...
ctest --test-dir "%BUILD%" -C Debug --output-on-failure
if errorlevel 1 goto :fail

echo.
call :coverage

echo.
echo ============================================================
echo  Готово: все модульные тесты пройдены.
echo ============================================================
pause
exit /b 0

rem =====================================================================
rem  Необязательный анализ покрытия: нужен g++ (MinGW) и gcovr.
rem =====================================================================
:coverage
where g++ >nul 2>nul
if errorlevel 1 (
    call :open_cpp_coverage
    exit /b 0
)

python -c "import gcovr" >nul 2>&1
if errorlevel 1 python -m pip install --quiet gcovr >nul 2>&1
python -c "import gcovr" >nul 2>&1
if errorlevel 1 (
    echo [Покрытие] gcovr не найден - шаг покрытия пропущен.
    exit /b 0
)

set "COVERAGE_BUILD=%ROOT%\build-coverage"
set "ROOT_SLASH=%ROOT:\=/%"

echo.
echo [Покрытие] Инструментированная сборка MinGW...
cmake -S "%ROOT%" -B "%COVERAGE_BUILD%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DTMAU_ENABLE_COVERAGE=ON
if errorlevel 1 goto :coverage_failed
cmake --build "%COVERAGE_BUILD%" --parallel
if errorlevel 1 goto :coverage_failed
ctest --test-dir "%COVERAGE_BUILD%" --output-on-failure
if errorlevel 1 goto :coverage_failed

python -m gcovr --root "%ROOT%" --filter "%ROOT_SLASH%/src/" --exclude ".*main\.cpp" --exclude-unreachable-branches --print-summary --output "%ROOT%\doc\coverage_report.txt" "%COVERAGE_BUILD%"
if errorlevel 1 goto :coverage_failed
python -m gcovr --root "%ROOT%" --filter "%ROOT_SLASH%/src/" --exclude ".*main\.cpp" --exclude-unreachable-branches --html-details "%ROOT%\doc\coverage_report.html" "%COVERAGE_BUILD%"
if errorlevel 1 goto :coverage_failed

echo [Покрытие] Отчёт сохранён: %ROOT%\doc\coverage_report.txt
exit /b 0

:coverage_failed
echo [Покрытие] Анализ не выполнен, смотрите сообщения выше.
exit /b 0

rem =====================================================================
rem  Резервный вариант покрытия для MSVC: OpenCppCoverage.
rem =====================================================================
:open_cpp_coverage
set "OCC="
for /f "delims=" %%O in ('where OpenCppCoverage.exe 2^>nul') do set "OCC=%%O"
if not defined OCC if exist "%ProgramFiles%\OpenCppCoverage\OpenCppCoverage.exe" set "OCC=%ProgramFiles%\OpenCppCoverage\OpenCppCoverage.exe"
if not defined OCC if exist "%LOCALAPPDATA%\Programs\OpenCppCoverage\OpenCppCoverage.exe" set "OCC=%LOCALAPPDATA%\Programs\OpenCppCoverage\OpenCppCoverage.exe"
if not defined OCC if exist "%ROOT%\tools\OpenCppCoverage\OpenCppCoverage.exe" set "OCC=%ROOT%\tools\OpenCppCoverage\OpenCppCoverage.exe"

if not defined OCC (
    echo [Покрытие] OpenCppCoverage и g++ не найдены - шаг покрытия пропущен.
    echo             Готовый отчёт уже лежит в %ROOT%\doc\coverage_report.txt
    exit /b 0
)

echo.
echo [Покрытие] Запуск OpenCppCoverage...
"%OCC%" --sources "%ROOT%\src" --excluded_sources "%ROOT%\src\main.cpp" ^
    --export_type html:"%ROOT%\doc\coverage" ^
    --export_type cobertura:"%ROOT%\doc\coverage.xml" ^
    -- "%BUILD%\test\Debug\task02_tests.exe"
if errorlevel 1 (
    echo [Покрытие] OpenCppCoverage завершился с ошибкой.
    exit /b 0
)
echo [Покрытие] HTML-отчёт: %ROOT%\doc\coverage\index.html
exit /b 0

:fail
echo.
echo ============================================================
echo  ОШИБКА: сборка или тесты завершились неудачно.
echo ============================================================
pause
exit /b 1
