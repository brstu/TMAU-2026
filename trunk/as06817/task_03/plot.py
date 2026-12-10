#!/usr/bin/env python3
# Построение графиков переходных процессов ЛР3 (вариант 17) по CSV-файлам
# демо-прогона (as06817_task03_app --demo). Запуск из каталога task_03:
#   python plot.py
# Результаты сохраняются в doc/img.

import csv
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

OUT_DIR = os.path.join("doc", "img")

TAU_LABEL = "такт t"
TEMP_LABEL = "температура y"
LINEAR_OPEN_CSV = "task03_open_linear.csv"


def read_csv(filename):
    """Чтение CSV с заголовком; возвращает список строк-словарей."""
    with open(filename, newline="") as file:
        return list(csv.DictReader(file))


def draw_process(csv_name, open_csv_name, title, ylabel, png_name):
    """График переходного процесса в стилистике задания: зелёный —
    объект без регулятора, синий — y(t) под регулятором, красный — u(t)."""
    rows = read_csv(csv_name)
    tau = [int(row["step"]) for row in rows]
    y = [float(row["output"]) for row in rows]
    u = [float(row["control"]) for row in rows]
    w = float(rows[0]["setpoint"])

    fig, ax_y = plt.subplots(figsize=(8, 5))
    ax_u = ax_y.twinx()

    if open_csv_name:
        open_rows = read_csv(open_csv_name)
        ax_y.plot([int(row["step"]) for row in open_rows],
                  [float(row["output"]) for row in open_rows],
                  color="green", label="объект без регулятора")

    ax_y.plot(tau, y, color="blue", label="y(t) с регулятором")
    ax_y.axhline(w, color="gray", linestyle="--", linewidth=1,
                 label="задание w")
    ax_u.plot(tau, u, color="red", linewidth=1.5, label="u(t)")

    ax_y.set_xlabel(TAU_LABEL)
    ax_y.set_ylabel(ylabel, color="blue")
    ax_u.set_ylabel("управление u", color="red")
    ax_y.set_title(title)
    ax_y.grid(True, linestyle=":")

    # Подписи двух осей в одной легенде.
    lines = ax_y.get_legend_handles_labels()[0] + ax_u.get_legend_handles_labels()[0]
    labels = ax_y.get_legend_handles_labels()[1] + ax_u.get_legend_handles_labels()[1]
    ax_y.legend(lines, labels, loc="lower right", fontsize=9)

    fig.tight_layout()
    fig.savefig(os.path.join(OUT_DIR, png_name), dpi=140)
    plt.close(fig)
    print(png_name)


def draw_setpoints():
    """Итоговый ПИД при разных задаваемых температурах."""
    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(8, 7), sharex=True)

    for csv_name, label in [("task03_set30.csv", "w = 30"),
                            ("task03_set60.csv", "w = 60"),
                            ("task03_set90.csv", "w = 90")]:
        rows = read_csv(csv_name)
        tau = [int(row["step"]) for row in rows]
        ax_y.plot(tau, [float(row["output"]) for row in rows], label=label)
        ax_u.plot(tau, [float(row["control"]) for row in rows], label=label)
        ax_y.axhline(float(rows[0]["setpoint"]), linestyle=":", linewidth=1)

    ax_y.set_ylabel(TEMP_LABEL)
    ax_y.set_title("ПИД-регулятор (Kp=1.0, Ki=0.2, Kd=0.3) при разных заданиях")
    ax_y.grid(True, linestyle=":")
    ax_y.legend()
    ax_u.set_xlabel(TAU_LABEL)
    ax_u.set_ylabel("управление u")
    ax_u.grid(True, linestyle=":")
    ax_u.axhline(100, color="red", linestyle="--", linewidth=1)
    ax_u.text(1, 102, "предел актуатора 100")

    fig.tight_layout()
    fig.savefig(os.path.join(OUT_DIR, "setpoints.png"), dpi=140)
    plt.close(fig)
    print("setpoints.png")


def draw_mode_b():
    """Режим Б: симуляция до |e| < eps — момент остановки отмечен."""
    fig, ax = plt.subplots(figsize=(8, 5))

    for csv_name, label in [
            ("task03_modeb30_eps05.csv", "eps = 0.5"),
            ("task03_modeb30_eps01.csv", "eps = 0.1"),
            ("task03_modeb30_eps005.csv", "eps = 0.05")]:
        rows = read_csv(csv_name)
        tau = [int(row["step"]) for row in rows]
        y = [float(row["output"]) for row in rows]
        ax.plot(tau, y, marker=".", markersize=4, label=label)
        ax.axvline(tau[-1], linestyle=":", linewidth=1)

    ax.axhline(30, color="gray", linestyle="--", linewidth=1,
               label="задание w = 30")
    ax.set_xlabel(TAU_LABEL)
    ax.set_ylabel(TEMP_LABEL)
    ax.set_title("Режим Б: останов при |e| < eps (окно 3 такта)")
    ax.grid(True, linestyle=":")
    ax.legend()

    fig.tight_layout()
    fig.savefig(os.path.join(OUT_DIR, "modeb.png"), dpi=140)
    plt.close(fig)
    print("modeb.png")


def draw_tuning_comparison(csv_names, labels, title, ylabel, png_name,
                           open_csv_name=None):
    """Сравнение П/ПИ/ПИД на одном графике."""
    fig, ax = plt.subplots(figsize=(8, 5))

    if open_csv_name:
        open_rows = read_csv(open_csv_name)
        ax.plot([int(row["step"]) for row in open_rows],
                [float(row["output"]) for row in open_rows],
                color="green", label="объект без регулятора")

    for csv_name, label in zip(csv_names, labels):
        rows = read_csv(csv_name)
        ax.plot([int(row["step"]) for row in rows],
                [float(row["output"]) for row in rows], label=label)

    w = float(read_csv(csv_names[0])[0]["setpoint"])
    ax.axhline(w, color="gray", linestyle="--", linewidth=1, label="задание w")
    ax.set_xlabel(TAU_LABEL)
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.grid(True, linestyle=":")
    ax.legend(loc="lower right", fontsize=9)

    fig.tight_layout()
    fig.savefig(os.path.join(OUT_DIR, png_name), dpi=140)
    plt.close(fig)
    print(png_name)


def main():
    os.makedirs(OUT_DIR, exist_ok=True)

    draw_process("task03_tune1_p.csv", LINEAR_OPEN_CSV,
                 "Настройка, шаг 1: П-регулятор, Kp = 0.5 (w = 30)",
                 TEMP_LABEL, "tune1_p.png")
    draw_process("task03_tune2_p.csv", LINEAR_OPEN_CSV,
                 "Настройка, шаг 2: П-регулятор, Kp = 2.0 (w = 30)",
                 TEMP_LABEL, "tune2_p.png")
    draw_process("task03_tune3_pi.csv", LINEAR_OPEN_CSV,
                 "Настройка, шаг 3: ПИ-регулятор, Kp = 0.8, Ki = 0.15 (w = 30)",
                 TEMP_LABEL, "tune3_pi.png")
    draw_process("task03_tune4_pid.csv", LINEAR_OPEN_CSV,
                 "Настройка, шаг 4: ПИД, Kp = 1.0, Ki = 0.2, Kd = 0.3 (w = 30)",
                 TEMP_LABEL, "tune4_pid.png")
    draw_setpoints()
    draw_mode_b()
    draw_tuning_comparison(
        ["task03_m2_p.csv", "task03_m2_pi.csv", "task03_m2_pid.csv"],
        ["П: Kp = 1.0", "ПИ: Kp = 0.8, Ki = 0.2",
         "ПИД: Kp = 1.0, Ki = 0.3, Kd = 0.1"],
        "Модель 2.1: П, ПИ и ПИД при w = 5",
        "выход y", "m2_tuning.png", "task03_open_m2.csv")
    draw_tuning_comparison(
        ["task03_m3_p1.csv", "task03_m3_pi.csv", "task03_m3_p2.csv"],
        ["П: Kp = 1.0", "ПИ: Kp = 1.0, Ki = 0.1",
         "П: Kp = 2.5"],
        "Уравнение 3.5 (Эйлер): П, ПИ и П с увеличенным Kp при w = 1.0",
        "выход y", "m3_tuning.png", "task03_open_m3.csv")


if __name__ == "__main__":
    main()
