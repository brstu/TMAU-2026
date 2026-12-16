
@echo off
chcp 65001 >nul
setlocal EnableExtensions

title TMAU-2026 - Task 03: Full Build

echo.
echo ============================================================
echo          PRACTICAL WORK 3 - FULL PROJECT BUILD
echo ============================================================
echo.

rem ============================================================
rem 1. PROJECT PATH
rem ============================================================

for %%I in ("%~dp0.") do set "PROJECT_ROOT=%%~fI"

set "VIRTUAL_DRIVE="
set "CSV_FOUND="

set "DOC_HTML=%PROJECT_ROOT%\doc\html"
set "DOC_IMG=%PROJECT_ROOT%\doc\img"

echo Project: %PROJECT_ROOT%
echo.

rem ============================================================
rem 2. MSYS2 GCC
rem ============================================================

if exist "D:\MSYS2\ucrt64\bin\g++.exe" (
    set "MSYS_BIN=D:\MSYS2\ucrt64\bin"
)

if not defined MSYS_BIN if exist "C:\msys64\ucrt64\bin\g++.exe" (
    set "MSYS_BIN=C:\msys64\ucrt64\bin"
)

if defined MSYS_BIN (
    set "PATH=%MSYS_BIN%;%PATH%"
    echo MSYS2: %MSYS_BIN%
)

rem ============================================================
rem 3. CHECK TOOLS
rem ============================================================

echo.
echo [1/8] Checking required tools...

where g++ >nul 2>nul
if errorlevel 1 (
    echo ERROR: GCC g++ not found.
    goto :fail
)

where cmake >nul 2>nul
if errorlevel 1 (
    echo ERROR: CMake not found.
    goto :fail
)

where mingw32-make >nul 2>nul
if errorlevel 1 (
    echo ERROR: mingw32-make not found.
    goto :fail
)

where python >nul 2>nul
if errorlevel 1 (
    echo ERROR: Python not found.
    goto :fail
)

where doxygen >nul 2>nul
if errorlevel 1 (
    echo ERROR: Doxygen not found.
    goto :fail
)

python -c "import matplotlib" >nul 2>nul
if errorlevel 1 (
    echo ERROR: Matplotlib is not installed.
    echo Install it using:
    echo python -m pip install matplotlib
    goto :fail
)

if not exist "src\main.cpp" (
    echo ERROR: src\main.cpp not found.
    goto :fail
)

if not exist "src\generate_demo_plots.py" (
    echo ERROR: generate_demo_plots.py not found.
    goto :fail
)

if not exist "Doxyfile" (
    echo ERROR: Doxyfile not found.
    goto :fail
)

echo All required tools are available.

rem ============================================================
rem 4. CREATE ASCII VIRTUAL DRIVE
rem ============================================================

echo.
echo [2/8] Preparing ASCII project path...

for %%D in (Z Y X W V U T S R Q) do (
    if not defined VIRTUAL_DRIVE (
        if not exist %%D:\ (
            set "VIRTUAL_DRIVE=%%D:"
        )
    )
)

if not defined VIRTUAL_DRIVE (
    echo ERROR: No free drive letter for SUBST.
    goto :fail
)

subst %VIRTUAL_DRIVE% "%PROJECT_ROOT%"

if errorlevel 1 (
    echo ERROR: Cannot create virtual drive.
    goto :fail
)

cd /d "%VIRTUAL_DRIVE%\"

if errorlevel 1 (
    echo ERROR: Cannot enter virtual project directory.
    goto :fail
)

echo Virtual project path: %CD%

rem ============================================================
rem 5. CMAKE CONFIGURATION
rem ============================================================

echo.
echo [3/8] Configuring CMake...

cmake -S . -B build\run_all_gcc ^
    -G "MinGW Makefiles" ^
    -DCMAKE_CXX_COMPILER=g++ ^
    -DCMAKE_MAKE_PROGRAM=mingw32-make ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DBUILD_TESTING=ON

if errorlevel 1 (
    echo ERROR: CMake configuration failed.
    goto :fail
)

rem ============================================================
rem 6. BUILD
rem ============================================================

echo.
echo [4/8] Building project...

cmake --build build\run_all_gcc --parallel

if errorlevel 1 (
    echo ERROR: Compilation failed.
    goto :fail
)

echo.
echo BUILD SUCCESSFUL.

rem ============================================================
rem 7. GOOGLE TEST
rem ============================================================

echo.
echo [5/8] Running Google Test...

pushd build\run_all_gcc

ctest --output-on-failure
set "TEST_RESULT=%ERRORLEVEL%"

popd

if not "%TEST_RESULT%"=="0" (
    echo ERROR: One or more tests failed.
    goto :fail
)

echo.
echo ALL TESTS PASSED.

rem ============================================================
rem 8. DEMONSTRATION PLOTS
rem ============================================================

echo.
echo [6/8] Generating demonstration plots...

python src\generate_demo_plots.py

if errorlevel 1 (
    echo ERROR: Demonstration plot generation failed.
    goto :fail
)

echo Demonstration plots generated.

rem ============================================================
rem 9. ACTUAL CSV PLOTS
rem ============================================================

echo.
echo [7/8] Checking real simulation results...

for %%F in (build\results\*.csv) do (
    if exist "%%F" set "CSV_FOUND=1"
)

if defined CSV_FOUND (
    echo CSV files found.
    echo Generating plots from actual simulation data...

    if not exist "src\plot_result.py" (
        echo ERROR: src\plot_result.py not found.
        goto :fail
    )

    python src\plot_result.py

    if errorlevel 1 (
        echo ERROR: Actual plot generation failed.
        goto :fail
    )

    echo Actual plots generated.
) else (
    echo No CSV files found in build\results.
    echo Actual plots will be skipped.
)

rem ============================================================
rem 10. DOXYGEN
rem ============================================================

echo.
echo [8/8] Generating Doxygen documentation...

if exist "doc\html" (
    rmdir /s /q "doc\html"
)

if exist "doc\html" (
    echo ERROR: Cannot remove old documentation.
    goto :fail
)

doxygen Doxyfile

if errorlevel 1 (
    echo ERROR: Doxygen generation failed.
    goto :fail
)

if not exist "doc\html\index.html" (
    echo ERROR: doc\html\index.html was not generated.
    goto :fail
)

echo.
echo DOXYGEN DOCUMENTATION GENERATED SUCCESSFULLY.

rem ============================================================
rem 11. CLEANUP VIRTUAL DRIVE
rem ============================================================

echo.
echo Preparing to open documentation...

rem Switch to the real path before removing SUBST.
cd /d "%PROJECT_ROOT%"

if defined VIRTUAL_DRIVE (
    subst %VIRTUAL_DRIVE% /d >nul 2>&1
)

rem ============================================================
rem 12. OPEN USING REAL D: PATH
rem ============================================================

echo.
echo ============================================================
echo                 ALL TASKS COMPLETED
echo ============================================================
echo.
echo Build:          SUCCESS
echo Google Test:    SUCCESS
echo Demo plots:     SUCCESS
echo Actual plots:   CHECKED
echo Doxygen:        SUCCESS
echo.
echo Documentation:
echo %DOC_HTML%\index.html
echo.
echo Images:
echo %DOC_IMG%
echo.

if exist "%DOC_HTML%\index.html" (
    start "" "%DOC_HTML%\index.html"
) else (
    echo WARNING: Documentation page not found.
)

if exist "%DOC_IMG%" (
    explorer "%DOC_IMG%"
) else (
    echo WARNING: Image directory not found.
)

pause
endlocal
exit /b 0

rem ============================================================
rem ERROR HANDLING
rem ============================================================

:fail

echo.
echo ============================================================
echo                    EXECUTION FAILED
echo ============================================================
echo.
echo Check the error messages above.
echo.

rem Return to physical path before deleting SUBST.
cd /d "%PROJECT_ROOT%" >nul 2>&1

if defined VIRTUAL_DRIVE (
    subst %VIRTUAL_DRIVE% /d >nul 2>&1
)

pause
endlocal
exit /b 1
