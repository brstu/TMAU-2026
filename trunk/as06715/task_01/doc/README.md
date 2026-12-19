 <p align="center">Министерство образования Республики Беларусь</p>
<p align="center">Учреждение образования</p>
<p align="center">«Брестский государственный технический университет»</p>
<p align="center">Кафедра ИИТ</p>

<br><br><br><br>

<p align="center">Практическая работа №3</p>
<p align="center">По дисциплине «Теория и моделирование автоматического управления»</p>
<p align="center">Тема: «ПИД-регуляторы и автоматизированное документирование»</p>

<br><br><br>

<p align="right">Выполнил:</p>
<p align="right">Студент 3 курса</p>
<p align="right">Группы АС-67</p>
<p align="right">Пашко Д. А.</p>
<p align="right">Проверил:</p>
<p align="right">Дворанинович Д. А.</p>

<br><br><br><br>

<p align="center">Брест 2026</p>

---

# Лабораторная работа — вариант 21

## Назначение

Программа моделирует три объекта, назначенные для 21-го варианта: Model 1.2, Model 2.7 и Model 3.5. Пользователь выбирает модель, входное воздействие, количество шагов и необходимые коэффициенты. Результаты выводятся в консоль, сохраняются в CSV и используются для построения графиков.

## Реализованные модели

| Модель | Название | Уравнение |
|---|---|---|
| Model 1.2 | Линейная система с задержкой управления | `y(τ+1) = a·y(τ) + b·u(τ-k)` |
| Model 2.7 | Релейная модель с гистерезисом | `y(τ+1) = a·y(τ) + b·relay(u(τ), y(τ))` |
| Model 3.5 | Гармоническая движущая сила | `dy/dt = b·sin(u)` |

Для Model 3.5 используется явный метод Эйлера с шагом `Δt`.

## Входные сигналы

- Ступенчатый: `u(τ) = const`.
- Импульсный: `u(0) = 1`, при `τ > 0` — `0`.
- Гармонический: `u(τ) = sin(τ)`.

## Структура проекта

```text
variant_21/
├── src/
│   ├── CMakeLists.txt
│   ├── main.cpp
│   ├── model.h
│   ├── model.cpp
│   ├── input_signal.h
│   ├── input_signal.cpp
│   ├── simulator.h
│   ├── simulator.cpp
│   ├── plot.py
│   └── run.bat
├── doc/
│   └── README.md
└── build/  (создаётся при сборке)
```

`model` содержит абстрактный класс динамической модели и три класса-наследника. `input_signal` задаёт абстрактный источник сигнала и реализации трёх входных воздействий. `simulator` выполняет расчёт, выводит таблицу и сохраняет CSV. `main.cpp` организует диалог с пользователем, проверяет устойчивость Model 1.2 и в конце запускает построение графиков.

## UML-диаграмма классов

```mermaid
classDiagram
    class DynamicModel {
        <<abstract>>
        +calculateNext(step, y, u) double
        +name() string
        +number() string
        +formula() string
    }
    class DelayModel {
        -a double
        -b double
        -delay int
        +isStable() bool
        +getA() double
    }
    class RelayModel {
        -a double
        -b double
        -epsilon double
        -relay(input, output) double
    }
    class DifferentialModel {
        -b double
        -dt double
    }
    class InputSignal {
        <<abstract>>
        +value(step) double
        +title() string
    }
    class StepSignal {
        -level double
    }
    class ImpulseSignal
    class HarmonicSignal
    class SimulationResult {
        +input vector~double~
        +output vector~double~
    }
    class Simulator {
        +run(model, signal, steps, initialValue) SimulationResult
        +printTable(result) void
        +saveCsv(path, model, signal, result) void
    }

    DynamicModel <|-- DelayModel
    DynamicModel <|-- RelayModel
    DynamicModel <|-- DifferentialModel
    InputSignal <|-- StepSignal
    InputSignal <|-- ImpulseSignal
    InputSignal <|-- HarmonicSignal
    Simulator ..> DynamicModel : использует
    Simulator ..> InputSignal : использует
    Simulator ..> SimulationResult : создаёт
```

## Проверка устойчивости Model 1.2

При нулевом входе модель имеет вид `y(τ+1) = a·y(τ)`. Характеристическое уравнение: `z - a = 0`, корень `z = a`. Условие асимптотической устойчивости: `|z| < 1`, то есть `|a| < 1`. Поскольку задержка относится к входному воздействию, она не меняет характеристическое уравнение свободного движения. Если условие не выполняется, программа выводит предупреждение перед симуляцией.

## Сборка и запуск

Требуются CMake, компилятор C++17, Python и библиотека Matplotlib. Для сборки и запуска в Windows необходимо выполнить `src/run.bat`. Скрипт автоматически конфигурирует CMake, демонстрирует компиляцию и запускает программу.

При ручной сборке из корня проекта:

```bash
cmake -S src -B build
cmake --build build --config Release
```

## Результаты

### Model 1.2 — линейная модель с задержкой управления

![График Model 1.2](model_1_2_step.png)

### Model 2.7 — нелинейная полиномиальная модель

![График Model 2.7](model_2_7_step.png)

### Model 3.5 — дифференциальное уравнение

![График Model 3.5](model_3_5_step.png)
