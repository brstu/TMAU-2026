@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"
echo =======================================
echo  [STEP 1/3] Compiling and Testing...
echo =======================================
cmake -S . -B build -G "MinGW Makefiles"
if errorlevel 1 goto configure_error
cmake --build build
if errorlevel 1 goto build_error
ctest --test-dir build --output-on-failure
if errorlevel 1 goto test_error
echo =======================================
echo  [STEP 2/3] Generating Doxygen Docs...
echo =======================================
doxygen Doxyfile
if errorlevel 1 goto doc_error
if not exist doc\html\index.html goto doc_error
echo =======================================
echo  [STEP 3/3] Execution Finished Successfully!
echo =======================================
pause
exit /b 0
:configure_error
echo [ERROR] CMake configuration failed!
goto failed
:build_error
echo [ERROR] Build failed!
goto failed
:test_error
echo [ERROR] Tests failed!
goto failed
:doc_error
echo [ERROR] Doxygen generation failed!
:failed
pause
exit /b 1
