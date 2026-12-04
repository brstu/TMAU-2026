# Практическая работа № 2 — ТМАУ (Вариант 9)
* **Полный отчёт с формулами, диаграммой классов, консольными протоколами и графиками:** [`doc/readme.md`](doc/readme.md)

## Быстрый запуск
* **Тесты (Google Test / Google Mock) + покрытие (`gcovr`):**
  ```bat
  run_tests.bat
  ```
* **Основная программа + график `result.csv`:**
  ```bat
  cd src
  build.bat
  ```
* **Построение всех графиков отчёта в каталог `doc\`:**
  ```bat
  py src\generate_doc_plots.py
  ```

## Тестовое покрытие и результаты

* **Способ запуска:** Локальный скрипт (`run_tests.bat`)
* **Всего модульных тестов:** 95
* **Успешно пройденных тестов:** 95 / 95

| Модуль / Класс | Покрытие строк (Line Coverage) | Покрытие функций (Func Coverage) | Статус |
| :--- | :---: | :---: | :---: |
| `ConsoleApp.cpp` | 76.2 % | 100.0 % | Low |
| `LinearModel11.cpp` | 100.0 % | 100.0 % | OK |
| `LinearModel11.h` | 100.0 % | 100.0 % | OK |
| `LinearModel19.cpp` | 100.0 % | 100.0 % | OK |
| `LinearModel19.h` | 100.0 % | 100.0 % | OK |
| `Model.h` | 100.0 % | 100.0 % | OK |
| `NonlinearModel21.cpp` | 100.0 % | 100.0 % | OK |
| `NonlinearModel22.cpp` | 100.0 % | 100.0 % | OK |
| `NonlinearModel22.h` | 100.0 % | 100.0 % | OK |
| `NonlinearModel23.cpp` | 100.0 % | 100.0 % | OK |
| `NonlinearModel23.h` | 100.0 % | 100.0 % | OK |
| `ODEModel33.cpp` | 100.0 % | 100.0 % | OK |
| `ODEModel33.h` | 100.0 % | 100.0 % | OK |
| `SignalGenerator.cpp` | 80.0 % | 100.0 % | OK |
| `SignalGenerator.h` | 100.0 % | 100.0 % | OK |
| `Simulator.cpp` | 100.0 % | 100.0 % | OK |
| `StabilityAnalyzer.cpp` | 98.0 % | 100.0 % | OK |
| `StabilityAnalyzer.h` | 100.0 % | 100.0 % | OK |
| **Итоговый результат** | **91.3 %** | **100.0 %** | **Success** |
