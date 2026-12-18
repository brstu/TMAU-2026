"""Build plots from the CSV files produced by pid_experiment."""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def read_trace(path):
    """Return sample numbers, output values and the setpoint."""
    with path.open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if not rows:
        raise ValueError(f"No data in {path}")
    return ([int(row["tau"]) for row in rows],
            [float(row["y_tau"]) for row in rows],
            float(rows[0]["setpoint"]))


def draw_comparison(source, output):
    """Compare P, PI and PID with the same initial conditions."""
    fig, axis = plt.subplots(figsize=(9, 5))
    for label, file_name, color, style in (
        ("П", "experiment_p.csv", "#B45309", "-"),
        ("ПИ", "experiment_pi.csv", "#2563EB", "-"),
        ("ПИД", "experiment_pid.csv", "#14866D", "--"),
    ):
        steps, values, goal = read_trace(source / file_name)
        axis.plot(steps, values, label=label, color=color,
                  linestyle=style, linewidth=2)
    axis.axhline(goal, color="#64748B", linestyle=":", label="Уставка")
    axis.set(title="Последовательный подбор коэффициентов",
             xlabel="Шаг моделирования", ylabel="Выходная величина y")
    axis.grid(alpha=0.2)
    axis.legend(loc="lower right")
    fig.tight_layout()
    fig.savefig(output / "pid_tuning_comparison.png", dpi=150)
    plt.close(fig)


def draw_setpoints(source, output):
    """Compare closed-loop responses for three different setpoints."""
    fig, axis = plt.subplots(figsize=(9, 5))
    for file_name, color in (
        ("experiment_low.csv", "#2563EB"),
        ("experiment_pid.csv", "#14866D"),
        ("experiment_high.csv", "#B45309"),
    ):
        steps, values, goal = read_trace(source / file_name)
        axis.plot(steps, values, label=f"Уставка {goal:g}", color=color,
                  linewidth=2)
        axis.axhline(goal, color=color, linestyle=":", alpha=0.7)
    axis.set(title="ПИД-регулятор при разных уставках",
             xlabel="Шаг моделирования", ylabel="Выходная величина y")
    axis.grid(alpha=0.2)
    axis.legend(loc="lower right")
    fig.tight_layout()
    fig.savefig(output / "pid_setpoint_comparison.png", dpi=150)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input-dir", type=Path, default=Path("."))
    parser.add_argument("--output-dir", type=Path, default=Path("doc"))
    options = parser.parse_args()
    options.output_dir.mkdir(parents=True, exist_ok=True)
    draw_comparison(options.input_dir, options.output_dir)
    draw_setpoints(options.input_dir, options.output_dir)


if __name__ == "__main__":
    main()
