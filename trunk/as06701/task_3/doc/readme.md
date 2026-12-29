<p align="center">Министерство образования Республики Беларусь</p>
<p align="center">Учреждение образования</p>
<p align="center">“Брестский Государственный технический университет”</p>
<p align="center">Кафедра ИИТ</p>
<br><br><br><br><br><br><br>
<p align="center">Практическая работа №2</p>
<p align="center">По дисциплине “Теория и методы автоматического управления”</p>
<br><br><br><br><br>
<p align="right">Выполнил:</p>
<p align="right">Студент 3 курса</p>
<p align="right">Группы АС-67</p>
<p align="right">Анбросенко Д. А.</p>
<p align="right">Проверил:</p>
<p align="right">Дворанинович Д. А.</p>
<br><br><br><br><br>
<p align="center">Брест 2026</p>



## 1. Постановка задачи

Реализовать систему автоматического управления на базе дискретного
ПИД-регулятора для объектов, полученных в ЛР №1 (модели 1.5, 2.7, 3.9).
Требуется:

- гибкие режимы симуляции (фиксированное число шагов / до установления);
- строгий табличный вывод (CSV);
- графическая визуализация переходных процессов;
- модульные тесты (Google Test);
- Doxygen-документация + автопубликация на GitHub Pages;
- скрипт локальной автоматизации `run_all.sh` (вместо `run_all.bat`).

## 2. Объект управления

В работе используются три дискретные модели из ЛР №1 (`src/models.h`):

| Модель | Уравнение | Особенности |
|--------|-----------|-------------|
| **1.5** | `y_{t+1} = a1·y_t + a2·y_{t-k} + b·u_t` | линейная, задержка `k` |
| **2.7** | `y_{t+1} = a·y_t + b·r_t`, `r_t = sign_гист(u_t, y_t)` | реле с гистерезисом |
| **3.9** | `y_{t+1} = y_t + Δt·b·tanh(u_t)` | нелинейный интегратор |

Выбор активного объекта — флаг `--plant 15|27|39`.

## 3. Дискретный ПИД-регулятор

Позиционный алгоритм (`src/pid_controller.h`):

```
u_k = Kp·e_k + Ki·Σ_{i=0..k} e_i·Δt + Kd·(e_k − e_{k−1})/Δt
```

Особенности реализации:

- **Anti-windup (условное интегрирование):** если `u_k` уже на пределе
  и ошибка «толкает» дальше в насыщение — интеграл не накапливается.
- **Ограничение выхода:** `u_k ∈ [uMin, uMax]` (физические лимиты актуатора).

## 4. Режимы симуляции

- **Режим A** (`--sim-mode A`): ровно `--n` шагов.
- **Режим B** (`--sim-mode B`): остановка при `|e_τ| < --eps`, но не более
  `--n` шагов (защита от зацикливания на неустойчивом объекте).

## 5. Сборка и запуск

Все графики и CSV для отчёта лежат в `doc/figures/`.
Каталог создаётся один раз:

```bash
mkdir -p doc/figures
```

Сборка:

```bash
cmake -S src -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j"$(nproc)"
```

Тесты:

```bash
ctest --test-dir build --output-on-failure
```

Полный цикл `build → test → doxygen` доступен через `./run_all.sh`,
однако графики и CSV в отчёт генерируются отдельными командами
(см. блок «Генерация артефактов» ниже) — так проще управлять
набором сценариев для отчёта.

### 5.1. Генерация артефактов для отчёта

Ниже — команды, которыми получены **все** рисунки и CSV,
приведённые в §10. Каждая команда независима.

```bash
# ---- Основные переходные процессы (режим A, n=300) ----

# Model 1.5, setpoint = 100
./build/aaaaa --closed-loop --plant 15 --setpoint 100 \
    --kp 2.0 --ki 0.3 --kd 0.05 --dt 0.1 \
    --umin 0 --umax 100 --sim-mode A --n 300 \
    --out doc/figures/result_15.csv
python3 src/plot.py --csv doc/figures/result_15.csv \
    --png doc/figures/result_15.png --no-show

# Model 2.7, setpoint = 1.0
./build/aaaaa --closed-loop --plant 27 --setpoint 1.0 \
    --kp 1.0 --ki 0.05 --kd 0.0 --dt 0.1 \
    --umin 0 --umax 10 --sim-mode A --n 300 \
    --out doc/figures/result_27.csv
python3 src/plot.py --csv doc/figures/result_27.csv \
    --png doc/figures/result_27.png --no-show

# Model 3.9, setpoint = 1.0
./build/aaaaa --closed-loop --plant 39 --setpoint 1.0 \
    --kp 5.0 --ki 0.0 --kd 0.2 --dt 0.1 \
    --umin 0 --umax 10 --sim-mode A --n 300 \
    --out doc/figures/result_39.csv
python3 src/plot.py --csv doc/figures/result_39.csv \
    --png doc/figures/result_39.png --no-show

# ---- Переходные процессы при разных заданиях ----

# Model 1.5, setpoint = 50
./build/aaaaa --closed-loop --plant 15 --setpoint 50 \
    --kp 2.0 --ki 0.3 --kd 0.05 --dt 0.1 \
    --umin 0 --umax 100 --sim-mode A --n 300 \
    --out doc/figures/result_15_sp50.csv
python3 src/plot.py --csv doc/figures/result_15_sp50.csv \
    --png doc/figures/result_15_sp50.png --no-show

# Model 1.5, setpoint = 150
./build/aaaaa --closed-loop --plant 15 --setpoint 150 \
    --kp 2.0 --ki 0.3 --kd 0.05 --dt 0.1 \
    --umin 0 --umax 100 --sim-mode A --n 300 \
    --out doc/figures/result_15_sp150.csv
python3 src/plot.py --csv doc/figures/result_15_sp150.csv \
    --png doc/figures/result_15_sp150.png --no-show

# Model 2.7, setpoint = 0.5
./build/aaaaa --closed-loop --plant 27 --setpoint 0.5 \
    --kp 1.0 --ki 0.05 --kd 0.0 --dt 0.1 \
    --umin 0 --umax 10 --sim-mode A --n 300 \
    --out doc/figures/result_27_sp05.csv
python3 src/plot.py --csv doc/figures/result_27_sp05.csv \
    --png doc/figures/result_27_sp05.png --no-show

# Model 2.7, setpoint = 1.2
./build/aaaaa --closed-loop --plant 27 --setpoint 1.2 \
    --kp 1.0 --ki 0.05 --kd 0.0 --dt 0.1 \
    --umin 0 --umax 10 --sim-mode A --n 300 \
    --out doc/figures/result_27_sp12.csv
python3 src/plot.py --csv doc/figures/result_27_sp12.csv \
    --png doc/figures/result_27_sp12.png --no-show

# Model 3.9, setpoint = 0.5
./build/aaaaa --closed-loop --plant 39 --setpoint 0.5 \
    --kp 5.0 --ki 0.0 --kd 0.2 --dt 0.1 \
    --umin 0 --umax 10 --sim-mode A --n 300 \
    --out doc/figures/result_39_sp05.csv
python3 src/plot.py --csv doc/figures/result_39_sp05.csv \
    --png doc/figures/result_39_sp05.png --no-show

# Model 3.9, setpoint = 2.0
./build/aaaaa --closed-loop --plant 39 --setpoint 2.0 \
    --kp 5.0 --ki 0.0 --kd 0.2 --dt 0.1 \
    --umin 0 --umax 10 --sim-mode A --n 300 \
    --out doc/figures/result_39_sp20.csv
python3 src/plot.py --csv doc/figures/result_39_sp20.csv \
    --png doc/figures/result_39_sp20.png --no-show

# ---- Режим Б (автостоп при |e| < eps) ----

./build/aaaaa --closed-loop --plant 15 --setpoint 100 \
    --kp 2.0 --ki 0.3 --kd 0.05 --dt 0.1 \
    --umin 0 --umax 100 --sim-mode B --eps 0.5 --n 2000 \
    --out doc/figures/result_15_modeB.csv
python3 src/plot.py --csv doc/figures/result_15_modeB.csv \
    --png doc/figures/result_15_modeB.png --no-show

./build/aaaaa --closed-loop --plant 27 --setpoint 1.0 \
    --kp 1.0 --ki 0.05 --kd 0.0 --dt 0.1 \
    --umin 0 --umax 10 --sim-mode B --eps 0.1 --n 2000 \
    --out doc/figures/result_27_modeB.csv
python3 src/plot.py --csv doc/figures/result_27_modeB.csv \
    --png doc/figures/result_27_modeB.png --no-show

./build/aaaaa --closed-loop --plant 39 --setpoint 1.0 \
    --kp 5.0 --ki 0.0 --kd 0.2 --dt 0.1 \
    --umin 0 --umax 10 --sim-mode B --eps 0.01 --n 2000 \
    --out doc/figures/result_39_modeB.csv
python3 src/plot.py --csv doc/figures/result_39_modeB.csv \
    --png doc/figures/result_39_modeB.png --no-show
```

### 5.2. Режим разомкнутого контура (ЛР №1, без регулятора)

Старый open-loop режим по-прежнему работает и полезен для сравнения:

```bash
./build/aaaaa --models 15,27,39 --input step --n 50 \
    --out doc/figures/openloop.csv
python3 src/plot.py --csv doc/figures/openloop.csv \
    --png doc/figures/openloop.png --no-show
```

## 6. Тестирование

- `test/test_models.cpp` — модели 1.5 / 2.7 / 3.9 (unit + GMock);
- `test/test_stability.cpp` — анализ устойчивости;
- `test/test_inputs.cpp` — генераторы входов;
- `test/test_pid.cpp` — **новое**: P-составляющая, интеграл, дифференциал,
  anti-windup, насыщение, reset, `dt > 0`, замкнутый контур на 1.5 и 3.9.

Запуск: `ctest --test-dir build --output-on-failure`.

## 7. Документация

Doxygen-конфиг — `Doxyfile`. HTML генерируется в `doc/html/` при запуске
`./run_all.sh` или CI-workflow `.github/workflows/docs.yml`.

GitHub Pages публикует `doc/html` автоматически после `git push` в `main`.

## 8. Настройка коэффициентов регулятора

### 8.1. Метод последовательного подбора (manual tuning)

1. **Kp:** установить `Ki = Kd = 0`. Увеличивать `Kp` от 0 до появления
   заметного перерегулирования или устойчивых колебаний. Затем уменьшить
   на 20–30 % — это базовая точка.
2. **Ki:** увеличивать медленно, чтобы устранить статическую ошибку.
   Слишком большой `Ki` → колебания и перерегулирование. Ориентир — время
   выхода на режим ≈ 3–5 постоянных объекта.
3. **Kd:** добавлять в последнюю очередь для снижения перерегулирования
   и ускорения. Слишком большой `Kd` усиливает шум/дребезг (особенно
   на релейном объекте 2.7 — там `Kd` лучше держать = 0).

### 8.2. Объект 1.5 (линейный, задержка k=2)

- `Kp` от 1.0 до 3.0; задержка даёт фазовое запаздывание — большие `Kp`
  склонны к колебаниям.
- `Ki` от 0.1 до 0.5 — убирает статическую ошибку.
- `Kd` 0…0.1 — уменьшает перерегулирование, не форсируя шум.
- **Рабочий набор:** `Kp=2.0, Ki=0.3, Kd=0.05`.

### 8.3. Объект 2.7 (реле с гистерезисом)

- Реле — кусочно-постоянный сигнал, поэтому `Kd` реагирует на фронты
  и «звенит». Ставим `Kd = 0`.
- `Kp ≈ 1.0–2.0` — умеренно, чтобы не входить в быстрый предельный цикл.
- `Ki ≈ 0.05–0.1` — небольшой, только для компенсации смещения.
- **Рабочий набор:** `Kp=1.0, Ki=0.05, Kd=0.0`.

### 8.4. Объект 3.9 (интегратор с насыщением)

- Объект сам интегрирует, поэтому P-регулирование уже даёт нулевую
  статическую ошибку. `Ki` не нужен: `Ki = 0` — иначе получаем двойной
  интегратор и «долгий хвост».
- `Kp ≈ 3–10` — чем больше, тем быстрее, но при больших `Kp` насыщение
  `tanh` даёт перерегулирование.
- `Kd ≈ 0.1–0.5` — придаёт демпфирование.
- **Рабочий набор:** `Kp=5.0, Ki=0.0, Kd=0.2`.

## 9. Результаты (переходные процессы)

Все рисунки и исходные CSV лежат в `doc/figures/`. Каждый рисунок
содержит две панели:

- **верхняя** — `setpoint` (красный пунктир) и `y` (синий, выход объекта);
- **нижняя** — `u` (зелёный, управляющее воздействие).

### 9.1. Основные графики (режим A, n = 300)

| Файл | Объект | Setpoint | Параметры ПИД |
|------|--------|----------|---------------|
| `result_15.png` | Model 1.5 | 100 °C | Kp = 2.0, Ki = 0.3, Kd = 0.05 |
| `result_27.png` | Model 2.7 | 1.0     | Kp = 1.0, Ki = 0.05, Kd = 0.0 |
| `result_39.png` | Model 3.9 | 1.0     | Kp = 5.0, Ki = 0.0, Kd = 0.2 |

![Model 1.5, setpoint = 100](figures/result_15.png)
![Model 2.7, setpoint = 1.0](figures/result_27.png)
![Model 3.9, setpoint = 1.0](figures/result_39.png)

### 9.2. Переходные процессы при разных заданиях

Model 1.5 при setpoint = 50 / 100 / 150:

![Model 1.5, setpoint = 50](figures/result_15_sp50.png)
![Model 1.5, setpoint = 100](figures/result_15.png)
![Model 1.5, setpoint = 150](figures/result_15_sp150.png)

Model 2.7 при setpoint = 0.5 / 1.0 / 1.2:

![Model 2.7, setpoint = 0.5](figures/result_27_sp05.png)
![Model 2.7, setpoint = 1.0](figures/result_27.png)
![Model 2.7, setpoint = 1.2](figures/result_27_sp12.png)

Model 3.9 при setpoint = 0.5 / 1.0 / 2.0:

![Model 3.9, setpoint = 0.5](figures/result_39_sp05.png)
![Model 3.9, setpoint = 1.0](figures/result_39.png)
![Model 3.9, setpoint = 2.0](figures/result_39_sp20.png)

### 9.3. Режим Б (автостоп по достижении |e| < ε)

| Файл | Объект | Setpoint | ε | Итог |
|------|--------|----------|---|------|
| `result_15_modeB.png` | Model 1.5 | 100 °C | 0.5   | остановка до n = 2000 |
| `result_27_modeB.png` | Model 2.7 | 1.0     | 0.1   | остановка до n = 2000 |
| `result_39_modeB.png` | Model 3.9 | 1.0     | 0.01  | остановка до n = 2000 |

![Model 1.5, режим Б](figures/result_15_modeB.png)
![Model 2.7, режим Б](figures/result_27_modeB.png)
![Model 3.9, режим Б](figures/result_39_modeB.png)

## 10. Выводы

- Реализован дискретный ПИД-регулятор с anti-windup и ограничением
  выхода, работающий с любым из трёх объектов ЛР №1.
- Поддержаны оба режима симуляции: фиксированный `n` и остановка
  по `|e| < ε`.
- Код покрыт Google Test (включая замкнутый контур), документирован
  Doxygen, публикуется на GitHub Pages автоматически.
- Настройка коэффициентов методом последовательного подбора даёт
  апериодический переходный процесс без перерегулирования для всех трёх
  объектов.
