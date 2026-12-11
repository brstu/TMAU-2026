# Обзор проекта

Данный раздел сгенерирован Doxygen из исходного кода лабораторной работы №3
по дисциплине «Теория и моделирование автоматического управления».

## Назначение

Программа моделирует замкнутую систему «объект управления + ПИД-регулятор».
Объекты взяты из лабораторной работы №1 (вариант 3):

| Объект | Класс | Уравнение |
| :--- | :--- | :--- |
| Model 1.3 | tmau::control::LinearPlant | y[k+1] = 0.5 y[k] + 0.1 y[k-1] + u[k] |
| Model 2.5 | tmau::control::FrictionPlant | y[k+1] = 0.8 y[k] + 0.5 sign(u)(1 - exp(-|u|)) |
| Model 3.7 | tmau::control::OdePlant | dy/dt = -exp(0.1) y + u, dt = 0.1 |

## Структура модулей

- tmau::control::IPlant — общий интерфейс объекта управления;
- tmau::control::LinearPlant, tmau::control::FrictionPlant,
  tmau::control::OdePlant — конкретные модели;
- tmau::control::createPlant — фабрика объектов;
- tmau::control::PidRegulator — дискретный ПИД-регулятор в инкрементной форме
  с ограничением управления;
- tmau::control::ClosedLoopSimulator — симулятор замкнутой системы;
- tmau::control::evaluateMetrics — показатели качества переходного процесса;
- tmau::control::writeSimulationCsv, tmau::control::writeSummaryCsv —
  экспорт журналов и сводной таблицы;
- tmau::control::DemoRunner — набор демонстрационных сценариев для отчёта;
- tmau::control::parseCommandLine, tmau::control::promptSimulation —
  командная строка и ручной мастер (запускается без аргументов).

## Алгоритм регулирования

Используется инкрементная (скоростная) форма ПИД-закона:

\f[
\Delta u_k = K_p (e_k - e_{k-1}) + K_i T_0 e_k
           + \frac{K_d}{T_0}(e_k - 2e_{k-1} + e_{k-2}),
\f]

\f[
u_k = \operatorname{clamp}(u_{k-1} + \Delta u_k,\ u_{\min},\ u_{\max}).
\f]

Ограничение выхода одновременно является простейшим анти-windup: пока
исполнительное устройство насыщено, интегральная составляющая не может
увеличить выход за пределы диапазона.

## Режимы симуляции

- **Режим А** — фиксированное число шагов \f$n\f$, задаваемое параметром
  `--steps` (по умолчанию 150).
- **Режим Б** — моделирование продолжается до тех пор, пока ошибка
  \f$|e| \le \varepsilon\f$ не подтвердится `--hold` раз подряд (по умолчанию
  5), но не более `--max-steps` шагов.

## Сборка и тесты

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DTMAU_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Модульные тесты расположены в каталоге `test` и используют Google Test.
Полный прогон включает 74 теста.

## Документация и отчёт

- Подробный отчёт: `doc/readme.md`;
- HTML-документация: `doc/html/index.html`;
- Демонстрационные данные: `results/`;
- Графики для отчёта: `doc/images/`.
