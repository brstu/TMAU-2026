@echo off
setlocal EnableExtensions EnableDelayedExpansion
set "PROJECT_ROOT=%~dp0"
cd /d "%PROJECT_ROOT%"

echo =============================================
echo  TMAU-2026 / Practical work 3 (as06804)
echo  Build + Google Test + coverage + Doxygen
echo =============================================

rem --- Toolchain -----------------------------------------------------------
set "MINGW_BIN=C:\mingw32\bin"
if defined MINGW_BIN_OVERRIDE set "MINGW_BIN=%MINGW_BIN_OVERRIDE%"
set "PATH=%MINGW_BIN%;%PATH%"

set "CMAKE_EXE="
if exist "%MINGW_BIN%\cmake.exe" set "CMAKE_EXE=%MINGW_BIN%\cmake.exe"
if not defined CMAKE_EXE (
    where cmake >nul 2>nul && set "CMAKE_EXE=cmake"
)
if not defined CMAKE_EXE (
    echo ERROR: cmake.exe not found. Set MINGW_BIN_OVERRIDE.
    goto failed
)

set "CC_EXE=%MINGW_BIN%\gcc.exe"
if not exist "%CC_EXE%" set "CC_EXE=gcc"
set "CXX_EXE=%MINGW_BIN%\g++.exe"
if not exist "%CXX_EXE%" set "CXX_EXE=g++"
set "MAKE_EXE=%MINGW_BIN%\mingw32-make.exe"
if not exist "%MAKE_EXE%" set "MAKE_EXE=mingw32-make"
set "GCOV_EXE=%MINGW_BIN%\gcov.exe"
if not exist "%GCOV_EXE%" set "GCOV_EXE=gcov"

echo [OK] CMake : %CMAKE_EXE%
echo [OK] C++   : %CXX_EXE%
echo [OK] Make  : %MAKE_EXE%
echo.

rem --- Google Test (offline cache, MinGW CMake has no CA roots) ------------
set "GTEST_ROOT=%TEMP%\tmau_gtest_cache\googletest-src"
if not exist "%GTEST_ROOT%\CMakeLists.txt" (
    echo Preparing Google Test v1.14.0...
    set "TMAU_GTEST_ROOT=%GTEST_ROOT%"
    python -c "import io, os, urllib.request, zipfile, shutil; d=os.environ['TMAU_GTEST_ROOT']; p=os.path.dirname(d); os.makedirs(p, exist_ok=True); shutil.rmtree(d, ignore_errors=True); b=urllib.request.urlopen('https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip', timeout=60).read(); z=zipfile.ZipFile(io.BytesIO(b)); z.extractall(p); n=[x for x in os.listdir(p) if x.startswith('googletest-') and os.path.isdir(os.path.join(p,x))]; os.rename(os.path.join(p,n[0]), d) if n else None"
    if not exist "%GTEST_ROOT%\CMakeLists.txt" (
        echo ERROR: could not prepare Google Test sources.
        goto failed
    )
)
echo [OK] GTest : %GTEST_ROOT%

rem --- ASCII mirror: MinGW make cannot handle Cyrillic paths --------------
set "WORK_ROOT=%TEMP%\tmau_task03_build"
if exist "%WORK_ROOT%" rmdir /s /q "%WORK_ROOT%"
mkdir "%WORK_ROOT%\src" "%WORK_ROOT%\test"
xcopy /E /I /Y /Q "src\*" "%WORK_ROOT%\src\" >nul
xcopy /E /I /Y /Q "test\*" "%WORK_ROOT%\test\" >nul
copy /Y "CMakeLists.txt" "%WORK_ROOT%\CMakeLists.txt" >nul
echo [OK] Work  : %WORK_ROOT%
echo.

pushd "%WORK_ROOT%"

echo [1/5] Configuring and building...
"%CMAKE_EXE%" -S . -B build -G "MinGW Makefiles" ^
    -DCMAKE_MAKE_PROGRAM="%MAKE_EXE%" ^
    -DCMAKE_C_COMPILER="%CC_EXE%" ^
    -DCMAKE_CXX_COMPILER="%CXX_EXE%" ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DTASK03_BUILD_TESTS=ON ^
    -DTASK03_ENABLE_COVERAGE=ON ^
    -DFETCHCONTENT_BASE_DIR="%TEMP%\tmau_gtest_cache\internal" ^
    -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST="%GTEST_ROOT%"
if errorlevel 1 goto failed

"%CMAKE_EXE%" --build build --parallel
if errorlevel 1 goto failed

echo.
echo [2/5] Google Test...
set "TEST_EXE=build\test\task03_tests.exe"
if not exist "%TEST_EXE%" set "TEST_EXE=build\test\Debug\task03_tests.exe"
if not exist "%TEST_EXE%" (
    echo ERROR: task03_tests.exe not found.
    goto failed
)
"%TEST_EXE%"
set "TEST_RESULT=%ERRORLEVEL%"
if not "%TEST_RESULT%"=="0" goto tests_failed

echo.
echo [3/5] Coverage (gcovr)...
set "GCOV_ARG=%GCOV_EXE:\=/%"
python -m gcovr --version >nul 2>nul
if errorlevel 1 (
    echo WARNING: gcovr is not installed, coverage step skipped.
) else (
    python -m gcovr --root . --filter src --exclude src/main.cpp ^
        --gcov-executable "%GCOV_ARG%" build
    if errorlevel 1 (
        echo WARNING: gcovr reported an error.
    )
)

popd

echo.
echo [4/5] Doxygen documentation...
set "DOXYGEN_EXE="
where doxygen.exe >nul 2>nul && set "DOXYGEN_EXE=doxygen.exe"
if not defined DOXYGEN_EXE if exist "%ProgramFiles%\doxygen\bin\doxygen.exe" (
    set "DOXYGEN_EXE=%ProgramFiles%\doxygen\bin\doxygen.exe"
)
if not defined DOXYGEN_EXE (
    echo WARNING: Doxygen not found. Prebuilt docs are in doc\html.
) else (
    "%DOXYGEN_EXE%" Doxyfile
    if errorlevel 1 (
        echo WARNING: Doxygen reported an error.
    ) else (
        echo Documentation: %PROJECT_ROOT%doc\html\index.html
    )
)

echo.
echo [5/5] Examples and plots...
set "APP=%WORK_ROOT%\build\src\task_03.exe"
if not exist "%APP%" set "APP=%WORK_ROOT%\build\src\Debug\task_03.exe"
if not exist "%APP%" (
    echo WARNING: executable not found, examples skipped.
) else (
    "%APP%" --examples
    if errorlevel 1 (
        echo WARNING: could not compute examples.
    ) else (
        set "PYTHON_CMD="
        where py.exe >nul 2>nul && set "PYTHON_CMD=py -3"
        if not defined PYTHON_CMD (
            where python.exe >nul 2>nul && set "PYTHON_CMD=python"
        )
        if defined PYTHON_CMD (
            !PYTHON_CMD! src\plot.py --examples doc\img
        ) else (
            echo WARNING: Python not found, plots were not redrawn.
        )
    )
)

echo.
echo =============================================
echo  DONE: build, tests and documentation.
echo =============================================
if not defined TASK03_NO_PAUSE pause
endlocal & exit /b 0

:tests_failed
popd
echo.
echo =============================================
echo  FAILURE: some tests did not pass.
echo =============================================
if not defined TASK03_NO_PAUSE pause
endlocal & exit /b %TEST_RESULT%

:failed
echo.
echo =============================================
echo  FAILURE: build or preparation step failed.
echo =============================================
if not defined TASK03_NO_PAUSE pause
endlocal & exit /b 1
