import csv
import os
import sys

import matplotlib
matplotlib.use("TkAgg")
import matplotlib.pyplot as plt

LABEL_TIME = "Время"
LABEL_OUTPUT = "Выход y"
LABEL_CONTROL = "Управление u"


def project_root():
    here = os.path.dirname(os.path.abspath(__file__))
    return os.path.dirname(here)


def read_csv(path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def plot_tuning():
    try:
        open_rows = read_csv("open_loop.csv")
        p_rows = read_csv("tune_p.csv")
        pi_rows = read_csv("tune_pi.csv")
        pid_rows = read_csv("tune_pid.csv")
    except FileNotFoundError as e:
        print(f"Нет CSV для демо: {e}")
        return

    fig, ax = plt.subplots(figsize=(10, 5))

    def x(row):
        return float(row["time"])

    def y(row):
        return float(row["y"])

    ax.plot([x(r) for r in open_rows], [y(r) for r in open_rows],
            "g--", label="Без регулятора")
    ax.plot([x(r) for r in p_rows], [y(r) for r in p_rows],
            label="П-регулятор")
    ax.plot([x(r) for r in pi_rows], [y(r) for r in pi_rows],
            label="ПИ-регулятор")
    ax.plot([x(r) for r in pid_rows], [y(r) for r in pid_rows],
            linewidth=2, label="ПИД-регулятор")

    w = float(pid_rows[0]["w"])
    ax.axhline(w, color="gray", linestyle=":", label=f"w = {w}")

    ax.set_title("Режим А (фиксированные 50 шагов): сравнение П, ПИ и ПИД")
    ax.set_xlabel(LABEL_TIME)
    ax.set_ylabel(LABEL_OUTPUT)
    ax.grid(True, linestyle=":")
    ax.legend()

    os.makedirs("doc/img", exist_ok=True)
    fig.tight_layout()
    fig.savefig("doc/img/tuning_compare.png", dpi=150)
    print("Сохранено: doc/img/tuning_compare.png")
    plt.show()


def plot_setpoints():
    try:
        rows25 = read_csv("set25.csv")
        rows50 = read_csv("set50.csv")
        rows75 = read_csv("set75.csv")
    except FileNotFoundError as e:
        print(f"Нет CSV для разных уставок: {e}")
        return

    fig, ax = plt.subplots(figsize=(8, 5))

    for rows, label in [(rows25, "w = 25"), (rows50, "w = 50"), (rows75, "w = 75")]:
        ax.plot([float(r["time"]) for r in rows],
                [float(r["y"]) for r in rows], label=label)

    ax.set_title("Режим А: ПИД-регулятор при разных заданных температурах (w = 25, 50, 75)")
    ax.set_xlabel(LABEL_TIME)
    ax.set_ylabel(LABEL_OUTPUT)
    ax.grid(True, linestyle=":")
    ax.legend()

    fig.tight_layout()
    fig.savefig("doc/img/setpoints.png", dpi=150)
    print("Сохранено: doc/img/setpoints.png")
    plt.show()


def plot_mode_b():
    try:
        rows1 = read_csv("modeb_eps05.csv")
        rows2 = read_csv("modeb_eps01.csv")
    except FileNotFoundError as e:
        print(f"Нет CSV для Режима Б: {e}")
        return

    fig, ax = plt.subplots(figsize=(8, 5))

    ax.plot([float(r["time"]) for r in rows1],
            [float(r["y"]) for r in rows1], label="eps = 0.5")
    ax.plot([float(r["time"]) for r in rows2],
            [float(r["y"]) for r in rows2], label="eps = 0.1")

    w = float(rows2[0]["w"])
    ax.axhline(w, color="gray", linestyle="--", label=f"w = {w}")

    ax.set_title("Режим Б: останов по |e| < epsilon")
    ax.set_xlabel(LABEL_TIME)
    ax.set_ylabel(LABEL_OUTPUT)
    ax.grid(True, linestyle=":")
    ax.legend()

    fig.tight_layout()
    fig.savefig("doc/img/mode_b.png", dpi=150)
    print("Сохранено: doc/img/mode_b.png")
    plt.show()


def plot_manual():
    try:
        rows = read_csv("manual_result.csv")
    except FileNotFoundError as e:
        print(f"Нет manual_result.csv: {e}")
        return

    fig, ax1 = plt.subplots(figsize=(9, 5))

    t = [float(r["time"]) for r in rows]
    y = [float(r["y"]) for r in rows]
    u = [float(r["u"]) for r in rows]
    w = float(rows[0]["w"])

    ax1.plot(t, y, color="blue", linewidth=2, label="y(t)")
    ax1.axhline(w, color="gray", linestyle=":", label="w")
    ax1.set_xlabel(LABEL_TIME)
    ax1.set_ylabel(LABEL_OUTPUT, color="blue")
    ax1.grid(True, linestyle=":")
    ax1.legend(loc="upper left")

    ax2 = ax1.twinx()
    ax2.plot(t, u, color="red", linestyle="--", label="u(t)")
    ax2.set_ylabel(LABEL_CONTROL, color="red")
    ax2.legend(loc="upper right")

    ax1.set_title("Ручной режим симуляции")
    fig.tight_layout()
    fig.savefig("doc/img/manual_result.png", dpi=150)
    print("Сохранено: doc/img/manual_result.png")
    plt.show()


def main():
    root = project_root()
    os.chdir(root)
    os.makedirs("doc/img", exist_ok=True)

    arg = sys.argv[1] if len(sys.argv) > 1 else ""
    if arg == "manual":
        plot_manual()
    else:
        plot_tuning()
        plot_setpoints()
        plot_mode_b()


if __name__ == "__main__":
    main()