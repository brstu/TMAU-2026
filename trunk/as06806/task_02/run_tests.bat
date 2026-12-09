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
    set "WORK_DIR=%TEMP%\tmau_as06806_task02"
    set "USED_TEMP=1"
    echo [!] Spaces or non-ASCII characters detected in path.
    echo [!] Building in temporary ASCII folder: !WORK_DIR!
    if exist "!WORK_DIR!" rmdir /s /q "!WORK_DIR!"
    mkdir "!WORK_DIR!"
    robocopy "%ORIG_DIR%" "!WORK_DIR!" /E /XD build build_app report _deps .git .vs .vscode >nul
    cd /d "!WORK_DIR!"
)

rem Add common MinGW/MSYS2 bin paths if mingw32-make is not already in PATH
where mingw32-make >nul 2>&1
if errorlevel 1 (
    for %%D in ("C:\msys64\ucrt64\bin" "C:\msys64\mingw64\bin" "C:\mingw64\bin" "C:\MinGW\bin") do (
        if exist "%%~D\mingw32-make.exe" (
            if exist "%%~D\g++.exe" set "PATH=%%~D;!PATH!"
        )
    )
)

set "BUILD_DIR=build"
set "REPORT_DIR=report"
set "DEPS_DIR=!WORK_DIR!\_deps"
set "TESTS_RC=0"
set "COVERAGE=OFF"
set "BUILD_JOBS=-j 4"
set "MAKEFLAGS="
set "MFLAGS="
set "GNUMAKEFLAGS="

if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
if exist "%REPORT_DIR%" rmdir /s /q "%REPORT_DIR%"
mkdir "%REPORT_DIR%"

echo =======================================
echo  Compiling project and running tests...
echo =======================================

where g++ >nul 2>&1
if errorlevel 1 goto configure_default
where gcc >nul 2>&1
if errorlevel 1 goto configure_default
where mingw32-make >nul 2>&1
if errorlevel 1 goto configure_default

set "COVERAGE=ON"
set "BUILD_JOBS="
cmake -S . -B "%BUILD_DIR%" -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Debug -DTMAU_ENABLE_COVERAGE=ON -DFETCHCONTENT_BASE_DIR="%DEPS_DIR%"
if not errorlevel 1 goto build_step

echo [!] MinGW Makefiles failed; falling back to default generator without coverage.
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"

:configure_default
set "COVERAGE=OFF"
set "BUILD_JOBS=-j 4"
echo [!] Using default CMake generator (without gcovr coverage).
cmake -S . -B "%BUILD_DIR%" -DTMAU_ENABLE_COVERAGE=OFF -DFETCHCONTENT_BASE_DIR="%DEPS_DIR%"
if errorlevel 1 goto error

:build_step
cmake --build "%BUILD_DIR%" --config Debug %BUILD_JOBS%
if errorlevel 1 goto error

echo.
echo =======================================
echo  Running Google Test...
echo =======================================

set "TEST_EXE="
if exist "%BUILD_DIR%\test\task_02_tests.exe" set "TEST_EXE=%BUILD_DIR%\test\task_02_tests.exe"
if exist "%BUILD_DIR%\test\Debug\task_02_tests.exe" set "TEST_EXE=%BUILD_DIR%\test\Debug\task_02_tests.exe"
if exist "%BUILD_DIR%\test\Release\task_02_tests.exe" set "TEST_EXE=%BUILD_DIR%\test\Release\task_02_tests.exe"
if not defined TEST_EXE (
    echo Error: task_02_tests.exe not found.
    goto error
)

"%TEST_EXE%" --gtest_output=xml:%REPORT_DIR%\test_results.xml > "%REPORT_DIR%\test_report.txt" 2>&1
if errorlevel 1 set "TESTS_RC=1"
type "%REPORT_DIR%\test_report.txt"

echo.
echo =======================================
echo  CTest
echo =======================================
pushd "%BUILD_DIR%"
ctest -C Debug --output-on-failure
if errorlevel 1 set "TESTS_RC=1"
popd

if "%COVERAGE%"=="ON" call :coverage

%PY% report_summary.py "%REPORT_DIR%"
%PY% -c "import json,os,sys,xml.etree.ElementTree as et; d=sys.argv[1]; xp=os.path.join(d,'test_results.xml'); jp=os.path.join(d,'coverage_summary.json'); x=et.parse(xp).getroot().attrib if os.path.isfile(xp) else {}; tot=int(x.get('tests',0)); fail=int(x.get('failures',0))+int(x.get('errors',0)); dis=int(x.get('disabled',0)); pas=tot-fail-dis; c=json.load(open(jp,encoding='utf-8')) if os.path.isfile(jp) else None; p=chr(37); bar=lambda v: '['+'#'*int(round(min(max(v,0),100)/5))+'.'*(20-int(round(min(max(v,0),100)/5)))+']'; row='{:<24} | {:>6} | {:<22} | {:>6} | {}'.format; sep='-'*25+'+'+'-'*8+'+'+'-'*24+'+'+'-'*8+'+'+'-'*8; print('\n'+'='*80+'\n Coverage Summary (summary.md)\n'+'='*80); tot and print('Tests: '+str(pas)+' / '+str(tot)+' passed\n'); c and print(row('Module / Class','Line','Graph','Func','Status')+'\n'+sep); c and [print(row(os.path.basename(e.get('filename','')),'{:.1f}{}'.format(float(e.get('line_percent') or 0),p),bar(float(e.get('line_percent') or 0)),'{:.1f}{}'.format(float(e.get('function_percent') or 0),p),'OK' if float(e.get('line_percent') or 0)>=80 else 'Low')) for e in sorted(c.get('files',[]),key=lambda i:i.get('filename',''))]; c and print(sep+'\n'+row('TOTAL','{:.1f}{}'.format(float(c.get('line_percent') or 0),p),bar(float(c.get('line_percent') or 0)),'{:.1f}{}'.format(float(c.get('function_percent') or 0),p),'Success' if fail==0 else 'Failed')+'\n'+'='*80)" "%REPORT_DIR%"

if "%USED_TEMP%"=="1" (
    if not exist "%ORIG_DIR%\report" mkdir "%ORIG_DIR%\report"
    robocopy "!WORK_DIR!\report" "%ORIG_DIR%\report" /E >nul
    cd /d "%ORIG_DIR%"
)

echo.
echo Reports saved in report\: test_report.txt, test_results.xml, summary.md

if not "%TESTS_RC%"=="0" goto failed

echo.
echo All tests passed.
pause
exit /b 0

:coverage
echo.
echo =======================================
echo  Code coverage (gcovr)
echo =======================================
%PY% -m gcovr --version >nul 2>&1
if errorlevel 1 (
    echo gcovr not found, installing...
    %PY% -m pip install gcovr
)
%PY% -m gcovr -r . --object-directory "%BUILD_DIR%" --filter "src/" --exclude "src/main.cpp" --txt "%REPORT_DIR%\coverage.txt" --html-details "%REPORT_DIR%\coverage.html" --json-summary "%REPORT_DIR%\coverage_summary.json" --json-summary-pretty --print-summary
exit /b 0

:failed
echo.
echo Some tests FAILED.
pause
exit /b 1

:error
if "%USED_TEMP%"=="1" cd /d "%ORIG_DIR%"
echo.
echo Build or run error.
pause
exit /b 1
