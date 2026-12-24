@echo off
setlocal EnableExtensions DisableDelayedExpansion
chcp 65001 >nul
pushd "%~dp0" || exit /b 1
set "LAB=%CD%"
set "CACHE="
set "CACHE_DIR=%TEMP%\TMAU_06713_PID_v1"
if not exist build mkdir build || goto failed
echo Preparing GCC, Google Test, Python and Doxygen...
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "tools\bootstrap.ps1" -Cache "%CACHE_DIR%" || goto failed
rem Some GCC tools require an ASCII path to their own libraries.
for %%D in (Z Y X W V U T S R Q P O N M L K J I H G F E) do if not defined CACHE (
    subst %%D: "%CACHE_DIR%" >nul 2>&1 && set "CACHE=%%D:"
)
if not defined CACHE goto failed
set "PATH=%CACHE%\gcc\bin;%SystemRoot%\System32;%SystemRoot%"
set "PYTHONHOME="
set "PYTHONPATH="
set "PYTHONUTF8=1"
set "TCL_LIBRARY=%CACHE%\python\tcl\tcl8.6"
set "TK_LIBRARY=%CACHE%\python\tcl\tk8.6"
set "MPLCONFIGDIR=%CACHE%\mpl"
set "PY=%CACHE%\python\python.exe"
set "DOX=%CACHE%\doxygen\doxygen.exe"
echo [1/4] Compiling control models and PID tests...
cd /d "%CACHE%" || goto failed
if not exist gtest.ready (
    g++ -std=c++17 -Igtest/include -Igtest -c gtest/src/gtest-all.cc gtest/src/gtest_main.cc || goto failed
    echo ok>gtest.ready
)
copy /y "%LAB%\src\control.*" . >nul || goto failed
copy /y "%LAB%\src\main.cpp" . >nul || goto failed
copy /y "%LAB%\test\test_pid.cpp" . >nul || goto failed
g++ -std=c++17 -Igtest/include -I. -c control.cpp main.cpp test_pid.cpp || goto failed
set "GCC_ROOT=%CACHE%/gcc"
set "GCC_LINK=-B%GCC_ROOT%/bin/ -B%GCC_ROOT%/lib/gcc/x86_64-w64-mingw32/15.2.0/ -B%GCC_ROOT%/x86_64-w64-mingw32/lib/ -L%GCC_ROOT%/lib"
g++ %GCC_LINK% -static control.o main.o -o pid20.exe || goto failed
g++ %GCC_LINK% -static control.o test_pid.o gtest-all.o gtest_main.o -o pid_tests.exe || goto failed
cd /d "%LAB%" || goto failed
copy /y "%CACHE%\pid20.exe" build\pid20.exe >nul || goto failed
echo [2/4] Running Google Test...
"%PY%" tools\run_tests.py "%CACHE%\pid_tests.exe" build\test-results.xml || goto failed
echo [3/4] Generating Doxygen documentation...
"%DOX%" Doxyfile || goto failed
echo [4/4] Simulating and drawing transition plots...
"%PY%" src\experiments.py %* || goto failed
if defined CACHE subst %CACHE% /d
popd
exit /b 0
:failed
echo Failed. See the diagnostic above.
cd /d "%LAB%"
if defined CACHE subst %CACHE% /d
popd
if /I not "%~1"=="--check" pause
exit /b 1
