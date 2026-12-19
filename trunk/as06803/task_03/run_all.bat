@echo off
setlocal
chcp 65001 >nul
pushd "%~dp0" || exit /b 1
echo [1/5] Настройка CMake
cmake -S . -B build -DBUILD_TESTING=ON || goto fail
echo [2/5] Сборка
cmake --build build --config Release || goto fail
echo [3/5] Google Test
ctest --test-dir build -C Release --output-on-failure || goto fail
echo [4/5] Документация Doxygen
doxygen Doxyfile || goto fail
echo [5/5] Интерактивное моделирование
build\bin\pid_06803.exe || goto fail
popd
pause
exit /b 0
:fail
echo Ошибка выполнения. Проверьте сообщения выше.
popd
pause
exit /b 1
