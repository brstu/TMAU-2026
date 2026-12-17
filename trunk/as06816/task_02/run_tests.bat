@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"
if exist C:\msys64\ucrt64\bin\g++.exe set "PATH=C:\msys64\ucrt64\bin;%PATH%"
echo ==========================================
echo TMAU Lab 2 - build, tests and coverage
echo ==========================================
py -3 --version
if errorlevel 1 (echo ERROR: Python launcher not found.& pause & exit /b 1)
if exist build for /r build %%f in (*.gcda) do del /q "%%f" 2>nul
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON || goto error
cmake --build build || goto error
ctest --test-dir build --output-on-failure --output-log "%CD%\build\test_results.txt" || goto error
py -3 -m gcovr --version >nul 2>&1
if errorlevel 1 py -3 -m pip install gcovr
if errorlevel 1 goto error
if not exist build\coverage mkdir build\coverage
REM main.cpp is only the executable entry point; application decisions are tested in Application.h.
py -3 -m gcovr -r . --filter "src/" --exclude "src/main.cpp" --txt build/coverage/summary.txt build || goto error
py -3 -m gcovr -r . --filter "src/" --exclude "src/main.cpp" --html-details build/coverage/index.html build || goto error
py -3 -m gcovr -r . --filter "src/" --exclude "src/main.cpp" --json-summary build/coverage/summary.json build || goto error
type build\coverage\summary.txt
py -3 update_coverage.py
if errorlevel 1 goto error
echo.
echo All checks completed. Reports: build\coverage\index.html
pause
exit /b 0
:error
echo.
echo ERROR: build, tests or coverage failed.
pause
exit /b 1
