@echo off
chcp 65001 > nul
cd /d "%~dp0"

echo ===================================================
echo  ЛР3 (as06707): Сборка, Тесты, Документация
echo ===================================================

if not exist build mkdir build
cd build

echo [1/3] Сборка проекта...
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
if %errorlevel% neq 0 (
    echo ОШИБКА: Сборка не удалась!
    pause
    exit /b
)

echo.
echo [2/3] Запуск тестов (ctest)...
ctest --output-on-failure -C Release

echo.
echo [3/3] Генерация Doxygen-документации...
cmake --build . --target doc

echo.
echo ===================================================
echo ЗАПУСК ПРОГРАММЫ...
echo ===================================================
cd ..

if not exist "build\task_03.exe" (
    echo ОШИБКА: build\task_03.exe не найден!
    pause
    exit /b
)

start "" "build\task_03.exe"

pause