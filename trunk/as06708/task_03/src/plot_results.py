#!/usr/bin/env python3
"""Visualisation of the PID control simulation results.

The script has two modes:

* single-run mode::

      python plot_results.py --csv results/linear_sp1.000000.csv \
          --out doc/images/simulation.png --show

  The ``--show`` option opens an interactive Matplotlib window after the
  figure has been saved.  Without it the script uses the non-interactive Agg
  backend, which is convenient for ``run_all.bat`` and CI.

* report mode (generates all figures used in ``doc/readme.md``)::

      python plot_results.py --report --results-dir results \
          --out-dir doc/images

The input CSV format is produced by ``tmau::writeCsv``:

``step,time_s,setpoint,y,error,u,p,i,d,saturated``
"""

from __future__ import annotations

import argparse
import csv
import sys
from pathlib import Path
from typing import Dict, List, Sequence

import matplotlib

# The default title and all axis labels are stored directly in this UTF-8
# source file.  Cyrillic text must not be passed through cmd.exe arguments:
# cmd.exe converts the UTF-8 bytes to the ANSI code page and the title becomes
# mojibake.  Interactive runs therefore request the window with an ASCII flag
# (--show) only.
_SHOW_REQUESTED = "--show" in sys.argv
if not _SHOW_REQUESTED:
    matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.table import Table  # noqa: E402

plt.rcParams["font.family"] = "DejaVu Sans"
plt.rcParams["axes.unicode_minus"] = False
plt.rcParams["figure.autolayout"] = True

# Colour palette used consistently in all figures.
COLOR_SETPOINT = "#d62728"
COLOR_OUTPUT = "#1f77b4"
COLOR_CONTROL = "#2ca02c"
COLOR_ERROR = "#9467bd"
COLOR_BAND = "#ff7f0e"

# Axis and legend labels reused across several figures.
LABEL_TIME = "Время, с"
LABEL_CONTROL = "Управление u"


def read_csv(path: Path) -> Dict[str, List[float]]:
    """Read a simulation CSV file into a dictionary of columns.

    Args:
        path: CSV file produced by the C++ simulation.

    Returns:
        Dictionary whose keys are column names and values are lists of floats.
    """
    columns: Dict[str, List[float]] = {}
    with path.open("r", encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames is None:
            raise ValueError(f"CSV file {path} has no header")
        for name in reader.fieldnames:
            columns[name] = []
        for row in reader:
            for name in reader.fieldnames:
                columns[name].append(float(row[name]))
    return columns


def _repair_mojibake(text: str) -> str:
    """Repair text that was UTF-8 encoded but decoded as Windows-1251.

    This can happen when a Russian title is passed through ``cmd.exe`` on a
    system whose ANSI code page is 1251.  The normal path avoids such
    arguments entirely; the helper keeps the ``--title`` option usable for
    manual experiments as well.
    """
    try:
        repaired = text.encode("cp1251").decode("utf-8")
    except (UnicodeEncodeError, UnicodeDecodeError):
        return text
    return repaired


def _finish_figure(fig: plt.Figure, output: Path, title: str | None = None,
                   show: bool = False) -> None:
    """Apply a common title, save the figure and optionally keep it open."""
    if title:
        fig.suptitle(title, fontsize=14, fontweight="bold")
        if show and fig.canvas.manager is not None:
            fig.canvas.manager.set_window_title(title)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=160, bbox_inches="tight")
    print(f"  created {output}")
    if not show:
        plt.close(fig)


def _plot_temperature_and_control(
    ax: plt.Axes,
    data: Dict[str, List[float]],
    title: str,
    show_control: bool = True,
) -> None:
    """Plot y(t), w(t) and optionally u(t) on a twin axis."""
    time = data["time_s"]
    ax.plot(time, data["setpoint"], "--", color=COLOR_SETPOINT,
            linewidth=1.8, label="Задание w")
    ax.plot(time, data["y"], color=COLOR_OUTPUT, linewidth=2.0,
            label="Выход y")
    ax.set_xlabel(LABEL_TIME)
    ax.set_ylabel("Температура, °C")
    ax.set_title(title, fontsize=11)
    ax.grid(True, alpha=0.35)

    if show_control:
        control_axis = ax.twinx()
        control_axis.plot(time, data["u"], color=COLOR_CONTROL,
                          linewidth=1.2, alpha=0.85, label=LABEL_CONTROL)
        control_axis.set_ylabel(LABEL_CONTROL, color=COLOR_CONTROL)
        control_axis.tick_params(axis="y", colors=COLOR_CONTROL)
        lines1, labels1 = ax.get_legend_handles_labels()
        lines2, labels2 = control_axis.get_legend_handles_labels()
        ax.legend(lines1 + lines2, labels1 + labels2, loc="best", fontsize=8)
    else:
        ax.legend(loc="best", fontsize=8)


def plot_single(csv_path: Path, output: Path, title: str,
                show: bool = False) -> None:
    """Plot one simulation run: output, setpoint, control and error."""
    data = read_csv(csv_path)
    fig, (ax_top, ax_bottom) = plt.subplots(
        2, 1, figsize=(10, 7), sharex=True,
        gridspec_kw={"height_ratios": [2.2, 1.0]},
    )
    # The common title is added by _finish_figure; avoid duplicating it in
    # the upper axes as well.
    _plot_temperature_and_control(ax_top, data, "")
    ax_bottom.plot(data["time_s"], data["error"], color=COLOR_ERROR,
                   linewidth=1.6, label="Ошибка e = w - y")
    ax_bottom.axhline(0.0, color="black", linewidth=0.8, alpha=0.6)
    ax_bottom.set_xlabel(LABEL_TIME)
    ax_bottom.set_ylabel("Ошибка, °C")
    ax_bottom.grid(True, alpha=0.35)
    ax_bottom.legend(loc="best", fontsize=8)
    _finish_figure(fig, output, title, show=show)


def plot_setpoint_family(
    results_dir: Path,
    out_dir: Path,
    prefix: str,
    setpoints: Sequence[float],
    title: str,
    output_name: str,
) -> None:
    """Create one vertical panel per setpoint for a given plant."""
    fig, axes = plt.subplots(len(setpoints), 1, figsize=(10, 3.0 * len(setpoints)),
                             sharex=True)
    if len(setpoints) == 1:
        axes = [axes]
    for axis, setpoint in zip(axes, setpoints):
        csv_path = results_dir / f"{prefix}{setpoint:.6f}.csv"
        data = read_csv(csv_path)
        _plot_temperature_and_control(
            axis, data, f"Задание w = {setpoint:g} °C", show_control=True
        )
    _finish_figure(fig, out_dir / output_name, title)


def plot_plant_comparison(results_dir: Path, out_dir: Path) -> None:
    """Compare the three plant models at the same setpoint."""
    cases = [
        ("linear_sp1.000000.csv", "Линейная модель (Model 1.8)"),
        ("nonlinear_sp1.000000.csv", "Нелинейная модель (Model 2.2)"),
        ("differential_sp1.000000.csv", "Дифференциальная модель (Model 3.6)"),
    ]
    fig, axes = plt.subplots(1, 3, figsize=(15, 4.6))
    for axis, (filename, label) in zip(axes, cases):
        data = read_csv(results_dir / filename)
        _plot_temperature_and_control(axis, data, label, show_control=True)
    _finish_figure(fig, out_dir / "plant_comparison.png",
                   "Сравнение объектов управления при w = 1 °C")


def plot_tuning_stages(results_dir: Path, out_dir: Path) -> None:
    """Plot the three sequential tuning stages for two plants."""
    stages = [
        ("linear_tune_p.csv", "Линейная: P-регулятор"),
        ("linear_tune_pi.csv", "Линейная: PI-регулятор"),
        ("linear_tune_pid.csv", "Линейная: PID-регулятор"),
        ("differential_tune_p.csv", "Дифференциальная: P-регулятор"),
        ("differential_tune_pi.csv", "Дифференциальная: PI-регулятор"),
        ("differential_tune_pid.csv", "Дифференциальная: PID-регулятор"),
    ]
    fig, axes = plt.subplots(2, 3, figsize=(16, 8.5))
    for axis, (filename, label) in zip(axes.flat, stages):
        data = read_csv(results_dir / filename)
        _plot_temperature_and_control(axis, data, label, show_control=False)
    _finish_figure(fig, out_dir / "tuning_stages.png",
                   "Этапы последовательной настройки ПИД-регулятора")


def plot_mode_b(results_dir: Path, out_dir: Path) -> None:
    """Show Mode B stopping for all three plants."""
    cases = [
        ("linear_mode_b.csv", "Линейная модель"),
        ("nonlinear_mode_b.csv", "Нелинейная модель"),
        ("differential_mode_b.csv", "Дифференциальная модель"),
    ]
    fig, axes = plt.subplots(1, 3, figsize=(16, 4.6))
    for axis, (filename, label) in zip(axes, cases):
        data = read_csv(results_dir / filename)
        _plot_temperature_and_control(axis, data, label, show_control=False)
        epsilon = 0.01
        axis.fill_between(
            data["time_s"],
            [value - epsilon for value in data["setpoint"]],
            [value + epsilon for value in data["setpoint"]],
            color=COLOR_BAND, alpha=0.18,
            label="Зона |e| <= epsilon",
        )
        axis.legend(loc="best", fontsize=8)
    _finish_figure(fig, out_dir / "mode_b.png",
                   "Режим Б: остановка при |e| <= epsilon")


def plot_pid_terms(results_dir: Path, out_dir: Path) -> None:
    """Plot the P, I and D contributions for the linear PID run."""
    data = read_csv(results_dir / "linear_tune_pid.csv")
    fig, (ax_top, ax_bottom) = plt.subplots(
        2, 1, figsize=(10, 7), sharex=True,
        gridspec_kw={"height_ratios": [1.2, 2.0]},
    )
    ax_top.plot(data["time_s"], data["u"], color=COLOR_CONTROL,
                linewidth=1.8, label="u = P + I + D")
    ax_top.set_ylabel(LABEL_CONTROL)
    ax_top.grid(True, alpha=0.35)
    ax_top.legend(loc="best", fontsize=8)

    ax_bottom.plot(data["time_s"], data["p"], label="P-составляющая",
                   linewidth=1.5)
    ax_bottom.plot(data["time_s"], data["i"], label="I-составляющая",
                   linewidth=1.5)
    ax_bottom.plot(data["time_s"], data["d"], label="D-составляющая",
                   linewidth=1.5)
    ax_bottom.axhline(0.0, color="black", linewidth=0.8, alpha=0.6)
    ax_bottom.set_xlabel(LABEL_TIME)
    ax_bottom.set_ylabel("Составляющие ПИД")
    ax_bottom.grid(True, alpha=0.35)
    ax_bottom.legend(loc="best", fontsize=8)
    _finish_figure(fig, out_dir / "pid_terms.png",
                   "Составляющие ПИД-регулятора (линейная модель)")


def _format_metric_cell(column: str, value: str) -> str:
    """Format a single value of the summary metrics table."""
    if column in {"kp", "ki", "kd"}:
        return f"{float(value):g}"
    if column == "overshoot_percent":
        return f"{float(value):.2f}"
    if column == "settling_time_s":
        number = float(value)
        return "—" if number < 0 else f"{number:.2f}"
    if column == "steady_state_error":
        return f"{float(value):.4f}"
    if column == "iae":
        return f"{float(value):.3f}"
    return value


def _style_metrics_table(table: Table) -> None:
    """Apply font, scale and row colours to a Matplotlib table."""
    table.auto_set_font_size(False)
    table.set_fontsize(7.5)
    table.scale(1.0, 1.3)
    for (row_index, _column_index), cell in table.get_celld().items():
        if row_index == 0:
            cell.set_facecolor("#dbe9f6")
            cell.set_text_props(fontweight="bold")
        elif row_index % 2 == 0:
            cell.set_facecolor("#f5f7fa")


def plot_metrics_table(results_dir: Path, out_dir: Path) -> None:
    """Render the summary metrics CSV as a PNG table for the report."""
    summary_path = results_dir / "demo_metrics.csv"
    if not summary_path.exists():
        print(f"  skip metrics table: {summary_path} not found")
        return

    with summary_path.open("r", encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if not rows:
        return

    columns = ["run", "mode", "kp", "ki", "kd", "steps",
               "overshoot_percent", "settling_time_s",
               "steady_state_error", "iae"]
    headers = ["Опыт", "Режим", "Kp", "Ki", "Kd", "Шагов",
               "Перерег., %", "t уст., с", "e уст.", "IAE"]

    cell_text = [
        [_format_metric_cell(column, row.get(column, "")) for column in columns]
        for row in rows
    ]

    fig, axis = plt.subplots(figsize=(15, 0.45 * len(rows) + 1.2))
    axis.axis("off")
    table = axis.table(cellText=cell_text, colLabels=headers,
                       loc="center", cellLoc="center")
    _style_metrics_table(table)
    _finish_figure(fig, out_dir / "metrics_table.png",
                   "Сводные показатели качества переходных процессов")


def generate_report(results_dir: Path, out_dir: Path) -> None:
    """Generate every figure used by the laboratory report."""
    out_dir.mkdir(parents=True, exist_ok=True)
    plot_setpoint_family(
        results_dir, out_dir, "linear_sp", (0.5, 1.0, 1.5),
        "Линейная модель: переходные процессы при разных заданиях",
        "linear_setpoints.png",
    )
    plot_setpoint_family(
        results_dir, out_dir, "nonlinear_sp", (0.5, 1.0, 2.0),
        "Нелинейная модель: переходные процессы при разных заданиях",
        "nonlinear_setpoints.png",
    )
    plot_setpoint_family(
        results_dir, out_dir, "differential_sp", (0.5, 1.0, 1.5),
        "Дифференциальная модель: переходные процессы при разных заданиях",
        "differential_setpoints.png",
    )
    plot_plant_comparison(results_dir, out_dir)
    plot_tuning_stages(results_dir, out_dir)
    plot_mode_b(results_dir, out_dir)
    plot_pid_terms(results_dir, out_dir)
    plot_metrics_table(results_dir, out_dir)
    print("All report figures generated.")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv", type=Path, help="single-run CSV file")
    parser.add_argument("--out", type=Path, help="single-run output PNG")
    parser.add_argument("--title", default="Переходный процесс САУ с ПИД-регулятором",
                        help="single-run figure title")
    parser.add_argument("--show", action="store_true",
                        help="open an interactive Matplotlib window")
    parser.add_argument("--report", action="store_true",
                        help="generate all figures for the report")
    parser.add_argument("--results-dir", type=Path, default=Path("results"),
                        help="directory with CSV files")
    parser.add_argument("--out-dir", type=Path, default=Path("doc/images"),
                        help="directory for report PNG files")
    args = parser.parse_args()

    if args.report:
        generate_report(args.results_dir, args.out_dir)
    elif args.csv is not None and args.out is not None:
        if not args.csv.exists():
            parser.error(f"CSV file not found: {args.csv}")
        plot_single(args.csv, args.out, _repair_mojibake(args.title),
                    show=args.show)
        if args.show:
            plt.show(block=True)
    else:
        parser.error("--csv and --out are required in single-run mode")


if __name__ == "__main__":
    main()
