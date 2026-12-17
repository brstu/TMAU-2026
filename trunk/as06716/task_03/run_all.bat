@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

echo =======================================
echo  [STEP 1/3] Building project (CMake)
echo =======================================
cmake -S . -B build
if errorlevel 1 goto :error
cmake --build build --config Release
if errorlevel 1 goto :error

echo.
echo =======================================
echo  [STEP 2/3] Running unit tests (ctest)
echo =======================================
pushd build
ctest -C Release -V --output-on-failure
set TESTS_RESULT=%errorlevel%
popd
if not "%TESTS_RESULT%"=="0" (
    echo [ERROR] Some tests failed!
    goto :error
)

echo.
echo =======================================
echo  [STEP 3/3] Generating Doxygen docs
echo =======================================
doxygen Doxyfile
if errorlevel 1 (
    echo [ERROR] Doxygen generation failed!
    goto :error
)
echo Documentation: doc\html\index.html

echo.
echo =======================================
echo  Execution finished successfully!
echo  Run the program: build\src\Release\task_03_as06716.exe
echo =======================================
pause
endlocal
exit /b 0

:error
echo.
echo ERROR: a step failed.
pause
endlocal
exit /b 1
