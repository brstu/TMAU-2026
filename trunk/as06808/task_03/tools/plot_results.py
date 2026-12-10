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
    tau, setpoint, y, u, _ = load(name)

    figure, (top, bottom) = plt.subplots(
        2, 1, figsize=(9, 6), sharex=True, gridspec_kw={"height_ratios": [2, 1]}
    )

    top.plot(tau, y, label="y(tau) — выход объекта", color="#1f77b4", linewidth=1.8)
    top.plot(tau, setpoint, "--", label="y* — задание", color="#d62728", linewidth=1.4)
    top.set_ylabel("Температура / выход y")
    top.set_title(title)
    top.grid(True, alpha=0.3)
    top.legend(loc="best")

    bottom.plot(tau, u, label="u(tau) — управление", color="#2ca02c", linewidth=1.6)
    bottom.set_xlabel(TAU_LABEL)
    bottom.set_ylabel("Управление u")
    bottom.grid(True, alpha=0.3)
    bottom.legend(loc="best")

    figure.tight_layout()
    figure.savefig(FIGURES / output, dpi=150)
    plt.close(figure)


def plot_tuning() -> None:
    figure, axis = plt.subplots(figsize=(9, 5))

    for name, label in TUNING_FILES.items():
        tau, _, y, _, _ = load(name)
        axis.plot(tau, y, label=label, linewidth=1.8)

    axis.axhline(2.0, linestyle="--", color="#555555", linewidth=1.2, label="y* = 2.0")
    axis.set_title("Подбор коэффициентов ПИД-регулятора")
    axis.set_xlabel(TAU_LABEL)
    axis.set_ylabel("Выход объекта y")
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

    tau, setpoint, y, u, _ = load(name)

    figure, (top, bottom) = plt.subplots(
        2, 1, figsize=(9, 6), sharex=True, gridspec_kw={"height_ratios": [2, 1]}
    )

    top.plot(tau, y, label="y(tau) — выход объекта", color="#1f77b4", linewidth=1.8)
    top.plot(tau, setpoint, "--", label="y* — задание", color="#d62728", linewidth=1.4)
    top.set_ylabel("Выход объекта y")
    top.set_title("Результат интерактивного моделирования")
    top.grid(True, alpha=0.3)
    top.legend(loc="best")

    bottom.plot(tau, u, label="u(tau) — управление", color="#2ca02c", linewidth=1.6)
    bottom.set_xlabel(TAU_LABEL)
    bottom.set_ylabel("Управление u")
    bottom.grid(True, alpha=0.3)
    bottom.legend(loc="best")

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

    if all((ROOT / name).exists() for name in TUNING_FILES):
        plot_tuning()
        print(f"[ok] {FIGURES / 'tuning.png'}")


if __name__ == "__main__":
    main()
