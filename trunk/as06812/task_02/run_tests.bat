@echo off

:: Переход в папку со скриптом
cd /d "%~dp0"

set BUILD_DIR=build
set COVERAGE=OFF

:: Проверка аргумента --coverage
if /i "%~1"=="--coverage" (
    set COVERAGE=ON
    set BUILD_DIR=build_coverage
) else if not "%~1"=="" (
    echo [ERROR] Usage: run_tests.bat [--coverage]
    pause
    exit /b 1
)

echo ===================================================
echo   Build and Run Tests (Variant 2)
echo   Coverage: %COVERAGE%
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

:: Конфигурация CMake с опцией покрытия
echo.
echo [STEP 1/3] Configuring project via CMake...
cmake .. -DCMAKE_BUILD_TYPE=Debug -DTMAU_ENABLE_COVERAGE=%COVERAGE%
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
set TEST_STATUS=%errorlevel%

cd ..

if %TEST_STATUS% neq 0 (
    echo [WARNING] Some tests failed.
    goto end
)

:: Генерация отчёта о покрытии
if "%COVERAGE%"=="ON" (
    echo.
    echo Generating coverage report...
    python -m gcovr --root . --filter "src/" --exclude ".*main\.cpp" --exclude-unreachable-branches --html-details doc/coverage.html --txt doc/coverage.txt %BUILD_DIR%
    if errorlevel 1 (
        echo [ERROR] gcovr failed. Make sure it is installed: pip install gcovr
    ) else (
        echo [OK] Reports saved to doc/coverage.html and doc/coverage.txt
        echo.
        if exist doc\coverage.txt (
            type doc\coverage.txt
        ) else (
            echo [WARNING] doc\coverage.txt not found.
        )
    )
)

:end
echo.
echo ===================================================
echo   Process finished. Press any key to exit.
echo ===================================================
pause >nul