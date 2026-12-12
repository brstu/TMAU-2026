# ПР №3 (Вариант 10 · `as06811`) — Системы с ПИД-регулятором

**Автор:** Мищенко А. Ф., БрГТУ, группа АС-68  
**Проверил:** Дворанинович Д. А.

## Состав проекта

- `CMakeLists.txt` — единая сборка ядра `pid_v10_lib`, приложения `pid_v10_app` и параметризованных Google Tests `pid_v10_tests`.
- `src/IPlant.hpp` — общий интерфейс объекта управления `tmau::as06811::IPlant`.
- `src/ProcessModels.hpp/.cpp` — модели варианта 10:
  - **Модель 3.4** (`QuadraticEulerPlant34`): $y(\tau+1) = y(\tau) + \Delta t(-a\,y^2(\tau) + b\,u(\tau))$
  - **Модель 1.10** (`DiscretePlant110`): $y(\tau+1) = a_1 y(\tau) + b_1 u(\tau) + b_2 u(\tau-2)$
  - **Модель 2.2** (`ClampPlant22`): $y(\tau+1) = a\,y(\tau) + b\,\operatorname{sat}(u(\tau), [u_{\min}, u_{\max}])$
- `src/DiscretePid.hpp/.cpp` — рекуррентный ПИД-регулятор с Anti-windup и пересчётом из $(K, T, T_d)$.
- `src/ControlLoopEngine.hpp/.cpp` — исполнитель контура (Режим А / Режим Б / каскадное расписание `executeSchedule`, экспорт CSV).
- `src/TerminalMenu.hpp/.cpp`, `src/app_entry.cpp` — консольный и пакетный интерфейс (`--batch`, `--export-csv`).
- `test/suite_*.cpp` — параметризованные тесты `TEST_P` и `TEST_F`.
- `src/plot_trace.py`, `src/build_report_charts.py` — построение графиков переходных процессов в `doc/img/`.
- `doc/readme.md` — полный отчёт по практической работе №3.

## Быстрый запуск (Windows)

```bat
run_project.bat
```

После сборки:
- `out\pid_v10_app.exe` — интерактивный режим или `out\pid_v10_app.exe --batch --export-csv trace.csv`
- `py src\build_report_charts.py` — генерация всех иллюстраций отчёта в `doc\img\`
- `py src\plot_trace.py trace.csv` — построение графика по сохранённому CSV
