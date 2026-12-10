#!/usr/bin/env python3
# Построение графика по результатам интерактивного запуска (results.csv).
# Запуск из каталога task_03: python src/plot.py
# Результат сохраняется в results_plot.png рядом с results.csv.

import csv
import os
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

BASE_DIR = Path.cwd()
CSV_FILE = BASE_DIR / "results.csv"
OUT_FILE = BASE_DIR / "results_plot.png"


def main():
    if not CSV_FILE.exists():
        print("Файл results.csv не найден. Сначала запустите приложение.")
        raise SystemExit(1)

    with open(CSV_FILE, "r", encoding="utf-8-sig", newline="") as file:
        rows = list(csv.DictReader(file))

    if not rows:
        print("Файл results.csv пуст.")
        raise SystemExit(1)

    step = [int(row["step"]) for row in rows]
    setpoint = [float(row["setpoint"]) for row in rows]
    output = [float(row["output"]) for row in rows]
    control = [float(row["control"]) for row in rows]

    fig, ax_temp = plt.subplots(figsize=(12, 7))
    ax_control = ax_temp.twinx()

    line_setpoint, = ax_temp.plot(
        step, setpoint, color="red", linestyle="--", linewidth=2.5,
        label="Заданная температура")
    line_output, = ax_temp.plot(
        step, output, color="green", linewidth=2.5,
        label="Фактическая температура")
    line_control, = ax_control.plot(
        step, control, color="blue", linewidth=2.5,
        label="Управляющее воздействие ПИД-регулятора")

    ax_temp.set_xlabel("Номер шага", fontsize=12)
    ax_temp.set_ylabel("Температура", fontsize=12)
    ax_control.set_ylabel("Управляющее воздействие u(t)", fontsize=12)
    ax_temp.set_title("Переходный процесс системы с ПИД-регулятором",
                      fontsize=15)
    ax_temp.grid(True, linestyle="--", alpha=0.5)

    lines = [line_setpoint, line_output, line_control]
    ax_temp.legend(lines, [line.get_label() for line in lines],
                   loc="upper left", fontsize=10, title="Обозначения линий")

    fig.tight_layout()
    fig.savefig(OUT_FILE, dpi=150)
    plt.close(fig)
    print(f"График сохранён: {OUT_FILE}")

    # На Windows сразу открываем картинку в программе просмотра по умолчанию.
    if os.name == "nt" and os.environ.get("PLOT_NO_OPEN") != "1":
        try:
            os.startfile(str(OUT_FILE))
        except OSError as error:
            print(f"Не удалось открыть график автоматически: {error}")


if __name__ == "__main__":
    main()
