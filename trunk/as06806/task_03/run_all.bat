@echo off
setlocal EnableExtensions EnableDelayedExpansion

cd /d "%~dp0"
set "ORIG_DIR=%CD%"
set "WORK_DIR=%CD%"
set "USED_TEMP=0"

set "PY=py"
where py >nul 2>&1
if errorlevel 1 set "PY=python"

%PY% -c "import os,sys; p=os.getcwd(); sys.exit(0 if all(32 < ord(c) < 128 for c in p) else 1)" >nul 2>&1
if errorlevel 1 (
    set "WORK_DIR=%TEMP%\tmau_as06806_task03"
    set "USED_TEMP=1"
    echo [!] Non-ASCII path detected. Building in temporary ASCII directory: !WORK_DIR!
    if exist "!WORK_DIR!" rmdir /s /q "!WORK_DIR!"
    mkdir "!WORK_DIR!"
    robocopy "%ORIG_DIR%" "!WORK_DIR!" /E /XD build build_app _deps report .git .vs .vscode >nul
    cd /d "!WORK_DIR!"
)

where mingw32-make >nul 2>&1
if errorlevel 1 (
    for %%D in ("C:\msys64\ucrt64\bin" "C:\msys64\mingw64\bin" "C:\mingw64\bin" "C:\MinGW\bin") do (
        if exist "%%~D\mingw32-make.exe" (
            if exist "%%~D\g++.exe" set "PATH=%%~D;!PATH!"
        )
    )
)

echo =======================================
echo  [STEP 1/3] Compiling and Testing...
echo =======================================
if exist build rmdir /s /q build
mkdir build
cd build

where mingw32-make >nul 2>&1
if not errorlevel 1 (
    cmake .. -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
) else (
    cmake ..
)
if errorlevel 1 (
    echo [ERROR] CMake configuration failed!
    cd /d "%ORIG_DIR%"
    exit /b 1
)

cmake --build .
if errorlevel 1 (
    echo [ERROR] Build failed!
    cd /d "%ORIG_DIR%"
    exit /b 1
)

ctest --output-on-failure
if errorlevel 1 (
    echo [ERROR] Tests failed!
    cd /d "%ORIG_DIR%"
    exit /b 1
)
cd ..

echo =======================================
echo  [STEP 2/3] Generating Doxygen Docs...
echo =======================================
where doxygen >nul 2>&1
if errorlevel 1 (
    echo [ERROR] doxygen not found in PATH! Install Doxygen to generate doc\html.
    cd /d "%ORIG_DIR%"
    exit /b 1
)

doxygen Doxyfile
if errorlevel 1 (
    echo [ERROR] Doxygen generation failed!
    cd /d "%ORIG_DIR%"
    exit /b 1
)

if "%USED_TEMP%"=="1" (
    if not exist "%ORIG_DIR%\doc\html" mkdir "%ORIG_DIR%\doc\html"
    robocopy "!WORK_DIR!\doc\html" "%ORIG_DIR%\doc\html" /E >nul
    cd /d "%ORIG_DIR%"
)

echo =======================================
echo  [STEP 3/3] Execution Finished Successfully!
echo =======================================
pause
exit /b 0
