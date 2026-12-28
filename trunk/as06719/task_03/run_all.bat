@echo off
chcp 65001 > nul
setlocal

cd /d "%~dp0"

echo ==========================================
echo       PID CONTROLLER - FULL BUILD
echo ==========================================

echo.
echo [1/5] Настройка CMake...
cmake -S . -B build -G "Visual Studio 17 2022"

if errorlevel 1 goto error

echo.
echo [2/5] Сборка проекта...
cmake --build build --config Debug

if errorlevel 1 goto error

echo.
echo [3/5] Запуск тестов...
ctest --test-dir build -C Debug --output-on-failure

if errorlevel 1 goto error

echo.
echo [4/5] Генерация документации Doxygen...

set "DOXYGEN=D:\Programs\Doxygen\bin\doxygen.exe"

if exist "%DOXYGEN%" (
    if exist "Doxyfile" (
        "%DOXYGEN%" Doxyfile
        if errorlevel 1 goto error

        if exist "doc\html\index.html" (
            echo.
            echo Открытие HTML-документации...
            start "" "doc\html\index.html"
        )
    ) else (
        echo Файл Doxyfile не найден.
    )
) else (
    echo Doxygen не найден. Генерация документации пропущена.
)

echo.
echo ==========================================
echo       ЗАПУСК МОДЕЛИРОВАНИЯ
echo ==========================================

echo.
echo [5/5] Запуск PIDController...
build\Debug\PIDController.exe

if errorlevel 1 goto error

echo.
echo Построение графиков...

py src\plot.py

if errorlevel 1 goto error

echo.
echo ==========================================
echo       ВСЕ ОПЕРАЦИИ ЗАВЕРШЕНЫ
echo ==========================================
pause
exit /b 0

:error
echo.
echo ==========================================
echo       ОШИБКА ВЫПОЛНЕНИЯ
echo ==========================================
pause
exit /b 1