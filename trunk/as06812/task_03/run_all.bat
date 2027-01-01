@echo off

:: Переход в папку со скриптом
cd /d "%~dp0"

set BUILD_DIR=build

echo ===================================================
echo   Build, Test and Documentation (Variant 2)
echo ===================================================

:: Проверка наличия CMakeLists.txt
if not exist CMakeLists.txt (
    echo [ERROR] CMakeLists.txt not found in current directory.
    pause
    exit /b 1
)

:: Чистка старой сборки
if exist %BUILD_DIR% (
    echo [STEP 0] Removing old build directory...
    rmdir /s /q %BUILD_DIR%
)
mkdir %BUILD_DIR%
cd %BUILD_DIR%

:: Конфигурация CMake
echo.
echo [STEP 1/3] Configuring project via CMake...
cmake .. -DCMAKE_BUILD_TYPE=Debug
if errorlevel 1 (
    echo [ERROR] CMake configuration failed.
    cd ..
    goto end
)

:: Сборка
echo.
echo [STEP 2/3] Building project modules...
cmake --build .
if errorlevel 1 (
    echo [ERROR] Compilation failed.
    cd ..
    goto end
)

:: Запуск тестов
echo.
echo [STEP 3/3] Running Google Test (ctest)...
ctest --output-on-failure
if errorlevel 1 (
    echo [ERROR] Some tests failed.
    cd ..
    goto end
)

cd ..

:: Генерация документации Doxygen
echo.
echo Generating Doxygen documentation...
where doxygen >nul 2>&1
if errorlevel 1 (
    echo [ERROR] doxygen not found in PATH.
    goto end
)
doxygen Doxyfile
if errorlevel 1 (
    echo [ERROR] Doxygen generation failed.
    goto end
)
if not exist doc\html\index.html (
    echo [ERROR] doc\html\index.html was not created.
    goto end
)
echo [OK] Documentation saved to doc\html

:end
echo.
echo ===================================================
echo   Process finished. Press any key to exit.
echo ===================================================
pause >nul