# -*- coding: utf-8 -*-
"""Построение графиков лабораторной работы №3 по данным results/summary.csv.

Запуск:
    python tools/plot_results.py
    python tools/plot_results.py --results results --output doc/images

Скрипт не требует pandas: используются только csv, pathlib и matplotlib.
"""

from __future__ import annotations

import argparse
import csv
from pathlib import Path
from typing import Dict, List, Sequence

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt  # noqa: E402

PLANTS = [
    ("linear", "Линейная модель 1.3", [1.0, 2.0, 3.0],
     ["linear_sp1", "linear_sp2", "linear_sp3"]),
    ("friction", "Модель 2.5 с трением", [0.8, 1.5, 2.2],
     ["friction_sp08", "friction_sp15", "friction_sp22"]),
    ("ode", "Модель 3.7 (ОДУ)", [1.0, 2.0, 3.0],
     ["ode_sp1", "ode_sp2", "ode_sp3"]),
]

COLORS = ["#1f77b4", "#d62728", "#2ca02c", "#9467bd", "#ff7f0e"]

LABEL_OUTPUT = "Выход y(t)"
LABEL_CONTROL = "Управление u(t)"
LABEL_TIME = "Время t, с"
LEGEND_LOCATION = "lower right"
COLOR_BLACK = "black"


def read_summary(results: Path) -> Dict[str, dict]:
    with (results / "summary.csv").open(newline="", encoding="utf-8") as stream:
        return {row["scenario"]: row for row in csv.DictReader(stream)}


def read_scenario(results: Path, name: str) -> dict:
    with (results / f"{name}.csv").open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    data = {"time": [], "setpoint": [], "output": [], "control": [], "error": []}
    for row in rows:
        data["time"].append(float(row["time_s"]))
        data["setpoint"].append(float(row["setpoint"]))
        data["output"].append(float(row["output"]))
        data["control"].append(float(row["control"]))
        data["error"].append(float(row["error"]))
    return data


def number(record: dict, key: str) -> float:
    return float(record[key])


def metrics_caption(record: dict) -> str:
    return (
        f"OS={number(record, 'overshoot_pct'):.2f} %, "
        f"ts={number(record, 'settling_time_s'):.2f} с, "
        f"IAE={number(record, 'iae'):.3f}"
    )


def save_figure(figure, output: Path, name: str) -> None:
    output.mkdir(parents=True, exist_ok=True)
    figure.savefig(output / name, dpi=170, bbox_inches="tight")
    plt.close(figure)
    print(f"  сохранено: {output / name}")


def plot_transients(results: Path, summary: Dict[str, dict], output: Path) -> None:
    for key, title, setpoints, scenarios in PLANTS:
        figure, axes = plt.subplots(
            2, 1, figsize=(10, 7), sharex=True,
            gridspec_kw={"height_ratios": [2.2, 1.0]},
        )
        for index, (scenario, setpoint) in enumerate(zip(scenarios, setpoints)):
            data = read_scenario(results, scenario)
            record = summary[scenario]
            color = COLORS[index]
            axes[0].plot(
                data["time"], data["output"], color=color, linewidth=1.8,
                label=f"w = {setpoint:g}: {metrics_caption(record)}",
            )
            axes[0].axhline(setpoint, color=color, linestyle="--", linewidth=1.0,
                            alpha=0.6)
            axes[1].plot(data["time"], data["control"], color=color,
                         linewidth=1.4)
        axes[0].set_ylabel(LABEL_OUTPUT)
        axes[0].set_title(f"{title}: переходные процессы при разных заданиях")
        axes[0].grid(True, alpha=0.3)
        axes[0].legend(fontsize=8, loc=LEGEND_LOCATION)
        axes[1].set_ylabel(LABEL_CONTROL)
        axes[1].set_xlabel(LABEL_TIME)
        axes[1].grid(True, alpha=0.3)
        figure.suptitle(f"ПИД-регулятор: {title}", fontsize=12)
        figure.tight_layout()
        save_figure(figure, output, f"transient_{key}.png")


def plot_laws(results: Path, summary: Dict[str, dict], output: Path) -> None:
    laws = [("P", "P"), ("PI", "PI"), ("PID", "PID")]
    for key, title, _, scenarios in PLANTS:
        setpoint = read_scenario(results, scenarios[1])["setpoint"][0]
        figure, axes = plt.subplots(
            2, 1, figsize=(10, 7), sharex=True,
            gridspec_kw={"height_ratios": [2.2, 1.0]},
        )
        for index, (law, prefix) in enumerate(laws):
            scenario = f"{key}_{prefix.lower()}"
            data = read_scenario(results, scenario)
            record = summary[scenario]
            color = COLORS[index]
            axes[0].plot(
                data["time"], data["output"], color=color, linewidth=1.8,
                label=f"{law}: {metrics_caption(record)}",
            )
            axes[1].plot(data["time"], data["control"], color=color,
                         linewidth=1.4)
        axes[0].axhline(setpoint, color=COLOR_BLACK, linestyle="--", linewidth=1.0,
                        alpha=0.6, label=f"задание w = {setpoint:g}")
        axes[0].set_ylabel(LABEL_OUTPUT)
        axes[0].set_title(f"{title}: сравнение законов регулирования")
        axes[0].grid(True, alpha=0.3)
        axes[0].legend(fontsize=8, loc=LEGEND_LOCATION)
        axes[1].set_ylabel(LABEL_CONTROL)
        axes[1].set_xlabel(LABEL_TIME)
        axes[1].grid(True, alpha=0.3)
        figure.tight_layout()
        save_figure(figure, output, f"laws_{key}.png")


def plot_tuning(results: Path, summary: Dict[str, dict], output: Path) -> None:
    laws = ["p", "pi", "pid"]
    for key, title, _, _ in PLANTS:
        figure, axes = plt.subplots(2, 3, figsize=(15, 7.5), sharex="col")
        for column, law in enumerate(laws):
            for variant in range(1, 5):
                scenario = f"tune_{key}_{law}_{variant}"
                data = read_scenario(results, scenario)
                record = summary[scenario]
                color = COLORS[variant - 1]
                label = (
                    f"Kp={number(record, 'kp'):g}, "
                    f"Ki={number(record, 'ki'):g}, "
                    f"Kd={number(record, 'kd'):g}"
                )
                axes[0, column].plot(data["time"], data["output"],
                                     color=color, linewidth=1.5, label=label)
                axes[1, column].plot(data["time"], data["control"],
                                     color=color, linewidth=1.2)
            setpoint = read_scenario(
                results, f"tune_{key}_{law}_1")["setpoint"][0]
            axes[0, column].axhline(setpoint, color=COLOR_BLACK, linestyle="--",
                                    linewidth=0.9, alpha=0.6)
            axes[0, column].set_title(f"{law.upper()}, w = {setpoint:g}")
            axes[0, column].grid(True, alpha=0.3)
            axes[1, column].set_xlabel(LABEL_TIME)
            axes[1, column].grid(True, alpha=0.3)
            if column == 0:
                axes[0, column].set_ylabel(LABEL_OUTPUT)
                axes[1, column].set_ylabel(LABEL_CONTROL)
        axes[0, 0].legend(fontsize=6.5, loc=LEGEND_LOCATION)
        axes[0, 1].legend(fontsize=6.5, loc=LEGEND_LOCATION)
        axes[0, 2].legend(fontsize=6.5, loc=LEGEND_LOCATION)
        figure.suptitle(
            f"{title}: пошаговая настройка коэффициентов", fontsize=13)
        figure.tight_layout()
        save_figure(figure, output, f"tuning_{key}.png")


def plot_mode_b(results: Path, summary: Dict[str, dict], output: Path) -> None:
    figure, axes = plt.subplots(2, 3, figsize=(15, 7.5))
    for column, (key, title, _, _) in enumerate(PLANTS):
        scenario = f"{key}_modeB"
        data = read_scenario(results, scenario)
        record = summary[scenario]
        epsilon = 0.01
        setpoint = data["setpoint"][0]
        axes[0, column].plot(data["time"], data["output"], color=COLORS[0],
                             linewidth=1.8, label="y(t)")
        axes[0, column].axhline(setpoint, color=COLOR_BLACK, linestyle="--",
                                linewidth=1.0, label="w")
        axes[0, column].axhspan(setpoint - epsilon, setpoint + epsilon,
                                color=COLORS[2], alpha=0.18,
                                label="|e| <= 0.01")
        axes[0, column].plot(data["time"][-1], data["output"][-1], "o",
                             color=COLORS[1], markersize=6)
        axes[0, column].set_title(
            f"{title}\nостановка на n={record['samples']}, "
            f"t={number(record, 'duration_s'):.2f} с")
        axes[0, column].set_ylabel(LABEL_OUTPUT)
        axes[0, column].set_xlabel(LABEL_TIME)
        axes[0, column].grid(True, alpha=0.3)
        axes[0, column].legend(fontsize=7, loc=LEGEND_LOCATION)

        axes[1, column].plot(data["time"], data["error"], color=COLORS[1],
                             linewidth=1.5, label="e(t)")
        axes[1, column].axhline(epsilon, color=COLORS[2], linestyle="--",
                                linewidth=1.0)
        axes[1, column].axhline(-epsilon, color=COLORS[2], linestyle="--",
                                linewidth=1.0)
        axes[1, column].axhline(0.0, color=COLOR_BLACK, linewidth=0.8)
        axes[1, column].set_ylabel("Ошибка e(t)")
        axes[1, column].set_xlabel(LABEL_TIME)
        axes[1, column].grid(True, alpha=0.3)
    figure.suptitle("Режим Б: остановка по |e| <= epsilon (5 шагов подряд)",
                    fontsize=13)
    figure.tight_layout()
    save_figure(figure, output, "mode_b.png")


def plot_law_metrics(summary: Dict[str, dict], output: Path) -> None:
    plants = ["linear", "friction", "ode"]
    plant_labels = ["Линейная", "Трение", "ОДУ"]
    laws = [("P", "_p"), ("PI", "_pi"), ("PID", "_pid")]
    metric_specs = [
        ("iae", "IAE, у.е.", True),
        ("overshoot_pct", "Перерегулирование, %", False),
        ("settling_time_s", "Время установления, с", True),
    ]

    figure, axes = plt.subplots(1, 3, figsize=(15, 4.6))
    width = 0.24
    positions = list(range(len(plants)))
    for axis, (field, title, log_scale) in zip(axes, metric_specs):
        for index, (law, suffix) in enumerate(laws):
            values = [
                number(summary[f"{plant}{suffix}"], field) for plant in plants
            ]
            axis.bar([p + (index - 1) * width for p in positions], values,
                     width=width, label=law, color=COLORS[index])
        axis.set_xticks(positions)
        axis.set_xticklabels(plant_labels)
        axis.set_title(title)
        axis.grid(True, axis="y", alpha=0.3)
        if log_scale:
            axis.set_yscale("log")
        axis.legend(fontsize=8)
    figure.suptitle("Показатели качества законов P / PI / PID", fontsize=13)
    figure.tight_layout()
    save_figure(figure, output, "laws_metrics.png")


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--results", default="results",
                        help="каталог с summary.csv и журналами сценариев")
    parser.add_argument("--output", default="doc/images",
                        help="каталог для PNG-файлов")
    arguments = parser.parse_args(argv)

    results = Path(arguments.results)
    output = Path(arguments.output)
    summary_path = results / "summary.csv"
    if not summary_path.exists():
        parser.error(f"не найден {summary_path}; сначала выполните --demo")

    summary = read_summary(results)
    print(f"Прочитано сценариев: {len(summary)}")
    plot_transients(results, summary, output)
    plot_laws(results, summary, output)
    plot_tuning(results, summary, output)
    plot_mode_b(results, summary, output)
    plot_law_metrics(summary, output)
    print("Готово.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
