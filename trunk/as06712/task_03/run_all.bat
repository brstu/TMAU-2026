@echo off
:: Эта команда заставляет батник всегда запускаться из своей папки (task_03)
cd /d "%~dp0"

echo =======================================
echo  [STEP 1/5] Cleaning old build files...
echo =======================================
if exist build (
    echo Removing old build directory...
    rmdir /s /q build
)

echo.
echo =======================================
echo  [STEP 2/5] Building project ^& Tests...
echo =======================================
mkdir build
cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    cd ..
    pause
    exit /b
)

cmake --build .
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    cd ..
    pause
    exit /b
)

echo.
echo =======================================
echo  [STEP 3/5] Running Unit Tests...
echo =======================================
ctest --output-on-failure
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Tests failed!
    cd ..
    pause
    exit /b
)

echo.
echo =======================================
echo  [STEP 4/5] Generating Coverage Report...
echo =======================================
:: Проверяем наличие gcovr
where gcovr >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    if not exist ..\doc mkdir ..\doc
    gcovr -r .. --html-details ../doc/coverage.html --txt ../doc/coverage.txt
    echo Coverage report generated in doc/
) else (
    echo [WARNING] gcovr is not installed. Skipping coverage report.
    echo To install, run: pip install gcovr
)

echo.
echo =======================================
echo  [STEP 5/5] Simulation, Plotting ^& Docs...
echo =======================================
:: Запускаем скомпилированную программу из папки src
.\src\task_03_app.exe

:: Запускаем питон-скрипт для построения графика
python ..\plot.py

:: Генерируем документацию Doxygen
where doxygen >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    doxygen ..\Doxyfile
    echo Doxygen docs generated in doc/html
) else (
    echo [WARNING] Doxygen is not installed or not in PATH.
)

cd ..
echo.
echo =======================================
echo  ALL DONE SUCCESSFULLY!
echo =======================================
pause