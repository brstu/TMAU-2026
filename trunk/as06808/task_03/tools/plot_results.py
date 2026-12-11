#!/usr/bin/env python3
"""Построение графиков переходных процессов по CSV-протоколам ПР №3.

Скрипт читает файлы, которые создаёт приложение в режиме `--demo`,
и сохраняет рисунки в doc/figures.
"""

from __future__ import annotations

import csv
import sys
from pathlib import Path
from typing import List, Tuple

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
FIGURES = ROOT / "doc" / "figures"
TAU_LABEL = "Шаг дискретного времени tau"
OUTPUT_LABEL = "y(tau) — выход объекта"
SETPOINT_LABEL = "y* — задание"
CONTROL_LABEL = "u(tau) — управление"
ERROR_LABEL = "e(tau) = y* - y"
OUTPUT_AXIS_LABEL = "Выход объекта y"
CONTROL_AXIS_LABEL = "Управление u"

SCENARIOS = {
    "linear_setpoint_1.csv": ("Линейный объект: y* = 1.0", "linear_sp1.png"),
    "linear_setpoint_2.csv": ("Линейный объект: y* = 2.0", "linear_sp2.png"),
    "linear_mode_b.csv": ("Линейный объект: режим Б (|e| <= 0.001)", "linear_mode_b.png"),
    "saturation_setpoint_1.csv": ("Объект с насыщением: y* = 1.0", "saturation_sp1.png"),
    "cubic_setpoint_1.csv": ("Кубическая динамика: y* = 1.0", "cubic_sp1.png"),
}

TUNING_FILES = {
    "linear_kp_low.csv": "Kp = 0.3, Ki = 0",
    "linear_setpoint_2.csv": "Kp = 0.8, Ki = 0.6, Kd = 0.1",
    "linear_kp_high.csv": "Kp = 6.0, Ki = 2.0",
}


def load(name: str) -> Tuple[List[int], List[float], List[float], List[float], List[float]]:
    tau: List[int] = []
    setpoint: List[float] = []
    y: List[float] = []
    u: List[float] = []
    error: List[float] = []

    with (ROOT / name).open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle, delimiter=";"):
            tau.append(int(row["tau"]))
            setpoint.append(float(row["setpoint"]))
            y.append(float(row["y"]))
            u.append(float(row["u"]))
            error.append(float(row["error"]))

    return tau, setpoint, y, u, error


def plot_scenario(name: str, title: str, output: str) -> None:
    tau, setpoint, y, u, error = load(name)

    figure, axis = plt.subplots(figsize=(9, 5))
    control_axis = axis.twinx()

    axis.plot(tau, y, label=OUTPUT_LABEL, color="#1f77b4", linewidth=1.8)
    axis.plot(tau, setpoint, "--", label=SETPOINT_LABEL, color="#d62728", linewidth=1.4)
    axis.plot(tau, error, label=ERROR_LABEL, color="#7f7f7f", linewidth=1.6)
    axis.axhline(0.0, color="#555555", linestyle=":", linewidth=1.0)
    control_axis.plot(tau, u, label=CONTROL_LABEL, color="#2ca02c", linewidth=1.6)

    axis.set_xlabel(TAU_LABEL)
    axis.set_ylabel(OUTPUT_AXIS_LABEL)
    control_axis.set_ylabel(CONTROL_AXIS_LABEL)
    axis.set_title(title)
    axis.grid(True, alpha=0.3)

    lines = axis.get_legend_handles_labels()[0] + control_axis.get_legend_handles_labels()[0]
    labels = axis.get_legend_handles_labels()[1] + control_axis.get_legend_handles_labels()[1]
    axis.legend(lines, labels, loc="best", fontsize=9)

    figure.tight_layout()
    figure.savefig(FIGURES / output, dpi=150)
    plt.close(figure)


def plot_combined() -> None:
    """Совмещённый график: все выходы и ошибки наложены на одну координатную
    плоскость."""
    present = [name for name in SCENARIOS if (ROOT / name).exists()]
    if not present:
        print("[skip] combined: нет CSV-файлов сценариев")
        return

    figure, axis = plt.subplots(figsize=(11, 6))

    for name in present:
        tau, _, y, _, error = load(name)
        label = SCENARIOS[name][0]
        axis.plot(tau, y, label=f"{label} — выход", linewidth=1.8)
        axis.plot(tau, error, "--", label=f"{label} — ошибка", linewidth=1.4)

    axis.axhline(0.0, color="#555555", linestyle=":", linewidth=1.0)
    axis.set_xlabel(TAU_LABEL)
    axis.set_ylabel(OUTPUT_AXIS_LABEL)
    axis.set_title("Совмещённые переходные процессы (выход и ошибка)")
    axis.grid(True, alpha=0.3)
    axis.legend(loc="best", fontsize=8)

    figure.tight_layout()
    figure.savefig(FIGURES / "combined.png", dpi=150)
    plt.close(figure)
    print(f"[ok] {FIGURES / 'combined.png'}")


def plot_tuning() -> None:
    figure, axis = plt.subplots(figsize=(9, 5))

    for name, label in TUNING_FILES.items():
        tau, _, y, _, _ = load(name)
        axis.plot(tau, y, label=label, linewidth=1.8)

    axis.axhline(2.0, linestyle="--", color="#555555", linewidth=1.2, label="y* = 2.0")
    axis.set_title("Подбор коэффициентов ПИД-регулятора")
    axis.set_xlabel(TAU_LABEL)
    axis.set_ylabel(OUTPUT_AXIS_LABEL)
    axis.grid(True, alpha=0.3)
    axis.legend(loc="best")

    figure.tight_layout()
    figure.savefig(FIGURES / "tuning.png", dpi=150)
    plt.close(figure)


def plot_interactive() -> None:
    """График по результатам интерактивного запуска (result_control.csv)."""
    name = "result_control.csv"
    if not (ROOT / name).exists():
        print(f"[skip] {name}: файл не найден, сначала выполните моделирование")
        raise SystemExit(1)

    tau, setpoint, y, u, error = load(name)

    figure, axis = plt.subplots(figsize=(9, 5))
    control_axis = axis.twinx()

    axis.plot(tau, y, label=OUTPUT_LABEL, color="#1f77b4", linewidth=1.8)
    axis.plot(tau, setpoint, "--", label=SETPOINT_LABEL, color="#d62728", linewidth=1.4)
    axis.plot(tau, error, label=ERROR_LABEL, color="#7f7f7f", linewidth=1.6)
    axis.axhline(0.0, color="#555555", linestyle=":", linewidth=1.0)
    control_axis.plot(tau, u, label=CONTROL_LABEL, color="#2ca02c", linewidth=1.6)

    axis.set_xlabel(TAU_LABEL)
    axis.set_ylabel(OUTPUT_AXIS_LABEL)
    control_axis.set_ylabel(CONTROL_AXIS_LABEL)
    axis.set_title("Результат интерактивного моделирования")
    axis.grid(True, alpha=0.3)

    lines = axis.get_legend_handles_labels()[0] + control_axis.get_legend_handles_labels()[0]
    labels = axis.get_legend_handles_labels()[1] + control_axis.get_legend_handles_labels()[1]
    axis.legend(lines, labels, loc="best", fontsize=9)

    figure.tight_layout()
    output = FIGURES / "interactive_result.png"
    figure.savefig(output, dpi=150)
    plt.close(figure)
    print(f"[ok] {output}")


def main() -> None:
    FIGURES.mkdir(parents=True, exist_ok=True)

    if "--interactive" in sys.argv:
        plot_interactive()
        return

    for name, (title, output) in SCENARIOS.items():
        if not (ROOT / name).exists():
            print(f"[skip] {name}: файл не найден, сначала запустите приложение с --demo")
            continue
        plot_scenario(name, title, output)
        print(f"[ok] {FIGURES / output}")

    plot_combined()

    if all((ROOT / name).exists() for name in TUNING_FILES):
        plot_tuning()
        print(f"[ok] {FIGURES / 'tuning.png'}")


if __name__ == "__main__":
    main()
