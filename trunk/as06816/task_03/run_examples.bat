@echo off
setlocal
cd /d "%~dp0"
if not exist build\TMAU_Lab3.exe (
    echo Build the project with run_all.bat first.
    exit /b 1
)
build\TMAU_Lab3.exe --examples doc\data
if errorlevel 1 exit /b 1
python src\plot.py --report doc\data doc\images
if errorlevel 1 exit /b 1
echo Report plots generated in doc\images.
