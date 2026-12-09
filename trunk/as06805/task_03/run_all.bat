@echo off
setlocal EnableExtensions
chcp 65001 >nul
cd /d "%~dp0"

set "ROOT=%~dp0"
set "BUILD=%ROOT%build"
set "CONFIG=Release"
set "EXE=%BUILD%\src\%CONFIG%\as06805_task_03.exe"

echo ============================================================
echo  TMAU, laboratory work No.3: PID control
echo ============================================================

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] cmake was not found in PATH.
    exit /b 1
)

echo.
echo [1/5] Configure
cmake -S "%ROOT%." -B "%BUILD%" -G "Visual Studio 17 2022" -A x64 -DTMAU_BUILD_TESTS=ON
if errorlevel 1 (
    echo [ERROR] CMake configure failed.
    exit /b 1
)

echo.
echo [2/5] Build
cmake --build "%BUILD%" --config %CONFIG% --parallel
if errorlevel 1 (
    echo [ERROR] Build failed.
    exit /b 1
)

echo.
echo [3/5] Tests
ctest --test-dir "%BUILD%" -C %CONFIG% --output-on-failure
if errorlevel 1 (
    echo [ERROR] Tests failed.
    exit /b 1
)

echo.
echo [4/5] Demo scenarios and plots
if not exist "%ROOT%results" mkdir "%ROOT%results"
"%EXE%" --demo "%ROOT%results"
if errorlevel 1 (
    echo [ERROR] Demo run failed.
    exit /b 1
)

where python >nul 2>nul
if errorlevel 1 (
    echo [WARN] Python was not found; plots are not generated.
) else (
    python "%ROOT%tools\plot_results.py" --results "%ROOT%results" --output "%ROOT%doc\images"
    if errorlevel 1 (
        echo [WARN] Plot generation failed. Install matplotlib and retry:
        echo        python -m pip install matplotlib
    )
)

echo.
echo [5/5] Doxygen
where doxygen >nul 2>nul
if errorlevel 1 (
    echo [ERROR] doxygen was not found in PATH.
    exit /b 1
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%ROOT%tools\build_docs.ps1"
if errorlevel 1 (
    echo [ERROR] Doxygen failed.
    exit /b 1
)
if not exist "%ROOT%doc\html\index.html" (
    echo [ERROR] doc\html\index.html was not created.
    exit /b 1
)

echo.
echo ============================================================
echo  Done: build, tests, results, plots and doc/html
echo ============================================================
echo  Ручной запуск программы: run_manual.bat
exit /b 0
