# Лабораторная работа №3 — ПИД-управление объектами ЛР №1

В этом каталоге находится самостоятельная реализация лабораторной работы №3
по дисциплине «Теория и моделирование автоматического управления».

- Отчёт: [doc/readme.md](doc/readme.md)
- Исходный код: [src](src)
- Модульные тесты Google Test: [test](test)
- Doxygen-документация: [doc/html/index.html](doc/html/index.html)
- Скрипт построения графиков: [tools/plot_results.py](tools/plot_results.py)
- Скрипт сборки документации: [tools/build_docs.ps1](tools/build_docs.ps1)
- Шаблон GitHub Pages: [doc/pages-workflow.yml](doc/pages-workflow.yml)

## Быстрый старт

Ручной запуск (программа сама спросит объект, режим, задание и коэффициенты):

```bat
run_manual.bat
```

или напрямую:

```bat
build\src\Release\as06805_task_03.exe
```

Без аргументов программа запускает ручной мастер ввода. Enter оставляет
значение по умолчанию, после прогона окно ждёт нажатия Enter.

Полная автоматизация (сборка, тесты, демо-сценарии, графики, Doxygen):

```bat
run_all.bat
```

Скрипт собирает проект (MSVC / Visual Studio 2022), запускает все тесты,
выполняет демонстрационные сценарии, строит графики и генерирует
Doxygen-документацию в `doc/html`.

Ручная сборка:

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DTMAU_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
build\src\Release\as06805_task_03.exe --demo results
```

## Примеры запуска

```bat
build\src\Release\as06805_task_03.exe --plant linear --mode A --setpoint 2 --steps 150
build\src\Release\as06805_task_03.exe --plant ode --mode B --eps 0.01 --csv ode_run.csv
build\src\Release\as06805_task_03.exe --plant friction --controller PID --kp 2.5 --ki 0.3 --kd 0.1
build\src\Release\as06805_task_03.exe --list
build\src\Release\as06805_task_03.exe --interactive
```

Полная справка: `as06805_task_03.exe --help`.

## Требования

- CMake 3.15 или новее;
- компилятор с поддержкой C++17 (проверено на MSVC 19.44);
- Google Test: используется вендорённая копия из соседней ЛР №2, при её
  отсутствии — автоматическая загрузка через `FetchContent`;
- Doxygen (для `doc/html`);
- Python 3 с `matplotlib` (для графиков отчёта).
