@echo off
chcp 65001 > nul
echo [1/3] Building...
cmake -B build -S . -DBUILD_TESTING=ON
cmake --build build --config Release
if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%

echo [2/3] Testing...
ctest --test-dir build -C Release --output-on-failure
if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%

echo [3/3] Running...
if exist build\src\Release\task3.exe (
    build\src\Release\task3.exe
) else (
    build\src\task3.exe
)

echo Generating plots...
python plot.py

echo =========================================
echo All tasks completed successfully.
echo =========================================
pause