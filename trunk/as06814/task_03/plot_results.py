"""Построение графиков переходных процессов по CSV-файлам симуляции.

Скрипт читает файлы, созданные run_all.bat в корне task_03, и сохраняет
три стандартных PNG-изображения в doc/img, а также график пользовательского
запуска (custom_result.png), если соответствующий CSV существует.
Требуется matplotlib.
"""

import csv
import os
from pathlib import Path

import matplotlib.pyplot as plt

TIME_AXIS_LABEL = "Время t, с"
OUTPUT_LABEL = "Выход y(t)"
CONTROL_LABEL = "Управление u(t)"


def read_trace(csv_path: Path):
    """Читает временной ряд из CSV и возвращает t, w, y, u."""
    with csv_path.open("r", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    t = [float(r["time"]) for r in rows]
    w = [float(r["setpoint"]) for r in rows]
    y = [float(r["output"]) for r in rows]
    u = [float(r["control"]) for r in rows]
    return t, w, y, u


def plot_tuning_steps(root_dir: Path, img_dir: Path):
    """Строит графики этапов настройки П-, ПИ- и ПИД-регуляторов."""
    stages = [
        ("tune_p.csv", "П-регулятор (Kp=2.0, Ki=0, Kd=0)", "#c0392b"),
        ("tune_pi.csv", "ПИ-регулятор (Kp=2.0, Ki=0.5, Kd=0)", "#2980b9"),
        ("tune_pid.csv", "ПИД-регулятор (Kp=2.0, Ki=0.5, Kd=0.05)", "#27ae60"),
    ]

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    plotted = False
    for fname, label, color in stages:
        path = root_dir / fname
        if not path.exists():
            print(f"Предупреждение: файл {fname} не найден, график пропущен.")
            continue
        t, w, y, u = read_trace(path)
        ax1.plot(t, y, label=label, color=color, linewidth=2)
        ax2.plot(t, u, label=label, color=color, linewidth=1.6)
        plotted = True

    if not plotted:
        plt.close(fig)
        return

    ax1.plot(t, w, "--", color="black", label="Уставка w = 5.0")
    ax1.set_title("Этапы настройки регулятора на объекте 3.2 (Вариант 14)")
    ax1.set_ylabel(OUTPUT_LABEL)
    ax1.grid(True)
    ax1.legend()

    ax2.set_xlabel(TIME_AXIS_LABEL)
    ax2.set_ylabel(CONTROL_LABEL)
    ax2.grid(True)
    ax2.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "tuning_stages.png", dpi=150)
    plt.close(fig)


def plot_different_setpoints(root_dir: Path, img_dir: Path):
    """Строит переходные процессы для трёх различных уставок."""
    cases = [
        ("setpoint_3.csv", "w = 3.0", "#16a085"),
        ("setpoint_5.csv", "w = 5.0", "#2980b9"),
        ("setpoint_8.csv", "w = 8.0", "#c0392b"),
    ]

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    plotted = False
    for fname, label, color in cases:
        path = root_dir / fname
        if not path.exists():
            print(f"Предупреждение: файл {fname} не найден, график пропущен.")
            continue
        t, w, y, u = read_trace(path)
        ax1.plot(t, y, label=f"{OUTPUT_LABEL} ({label})", color=color, linewidth=2)
        ax1.plot(t, w, ":", color=color, linewidth=1.2)
        ax2.plot(t, u, label=f"Сигнал u(t) ({label})", color=color, linewidth=1.6)
        plotted = True

    if not plotted:
        plt.close(fig)
        return

    ax1.set_title("Переходные процессы при разных заданных значениях (ПИД, Model 3.2)")
    ax1.set_ylabel(OUTPUT_LABEL)
    ax1.grid(True)
    ax1.legend()

    ax2.set_xlabel(TIME_AXIS_LABEL)
    ax2.set_ylabel(CONTROL_LABEL)
    ax2.grid(True)
    ax2.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "setpoints_comparison.png", dpi=150)
    plt.close(fig)


def plot_plant_comparison(root_dir: Path, img_dir: Path):
    """Сравнивает работу САУ с моделями 1.4, 2.8 и 3.2."""
    fig, axes = plt.subplots(1, 3, figsize=(16, 4.8))
    ax14, ax28, ax32 = axes
    plotted = False

    path14 = root_dir / "model14_mode_a.csv"
    if path14.exists():
        t0, w0, y0, _ = read_trace(path14)
        ax14.plot(t0, y0, label=OUTPUT_LABEL, color="#c0392b", linewidth=2)
        ax14.plot(t0, w0, "--", label="Уставка w = 1.0", color="black")
        ax14.set_title("Model 1.4, режим А\n(реакция на приращение u)")
        ax14.set_xlabel(TIME_AXIS_LABEL)
        ax14.set_ylabel("y(t)")
        ax14.grid(True)
        ax14.legend()
        plotted = True
    else:
        print("Предупреждение: файл model14_mode_a.csv не найден.")

    path28 = root_dir / "model28_mode_b.csv"
    if path28.exists():
        t1, w1, y1, _ = read_trace(path28)
        ax28.plot(t1, y1, label=OUTPUT_LABEL, color="#8e44ad", linewidth=2)
        ax28.plot(t1, w1, "--", label="Уставка w = 1.0", color="black")
        ax28.set_title(f"Model 2.8, режим Б\nостанов t={t1[-1]:.1f} с, |e|<=0.05")
        ax28.set_xlabel(TIME_AXIS_LABEL)
        ax28.set_ylabel("y(t)")
        ax28.grid(True)
        ax28.legend()
        plotted = True
    else:
        print("Предупреждение: файл model28_mode_b.csv не найден.")

    path32 = root_dir / "model32_mode_b.csv"
    if path32.exists():
        t2, w2, y2, _ = read_trace(path32)
        ax32.plot(t2, y2, label=OUTPUT_LABEL, color="#e67e22", linewidth=2)
        ax32.plot(t2, w2, "--", label="Уставка w = 5.0", color="black")
        ax32.set_title(f"Model 3.2, режим Б\nостанов t={t2[-1]:.1f} с, |e|<=0.05")
        ax32.set_xlabel(TIME_AXIS_LABEL)
        ax32.set_ylabel("y(t)")
        ax32.grid(True)
        ax32.legend()
        plotted = True
    else:
        print("Предупреждение: файл model32_mode_b.csv не найден.")

    if not plotted:
        plt.close(fig)
        return

    fig.tight_layout()
    fig.savefig(img_dir / "models_comparison.png", dpi=150)
    plt.close(fig)


def plot_custom_run(root_dir: Path, img_dir: Path):
    """Строит график для CSV-файла пользовательского запуска."""
    csv_name = os.environ.get("CUSTOM_CSV", "custom_result.csv")
    path = Path(csv_name)
    if not path.is_absolute():
        path = root_dir / path
    if not path.exists():
        return

    t, w, y, u = read_trace(path)
    if not t:
        return

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 6.5), sharex=True)

    ax1.plot(t, y, label=OUTPUT_LABEL, color="#0077b6", linewidth=2)
    ax1.plot(t, w, "--", label=f"Уставка w = {w[0]:g}", color="black")
    ax1.set_title(
        f"Пользовательский запуск: w = {w[0]:g}, "
        f"конечное время t = {t[-1]:.1f} с"
    )
    ax1.set_ylabel(OUTPUT_LABEL)
    ax1.grid(True)
    ax1.legend()

    ax2.plot(t, u, label=CONTROL_LABEL, color="#e67e22", linewidth=1.8)
    ax2.set_xlabel(TIME_AXIS_LABEL)
    ax2.set_ylabel(CONTROL_LABEL)
    ax2.grid(True)
    ax2.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "custom_result.png", dpi=150)
    plt.close(fig)


def main():
    """Точка входа: читает CSV и сохраняет графики."""
    root = Path(__file__).resolve().parent
    img_dir = root / "doc" / "img"
    img_dir.mkdir(parents=True, exist_ok=True)

    plot_tuning_steps(root, img_dir)
    plot_different_setpoints(root, img_dir)
    plot_plant_comparison(root, img_dir)
    plot_custom_run(root, img_dir)
    print("Графики успешно сохранены в doc/img/.")


if __name__ == "__main__":
    main()
