#!/usr/bin/env python3
"""Интерактивная визуализация CSV-траектории САУ с ПИД-регулятором (вариант 10)."""

from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
import os
from pathlib import Path

import matplotlib.pyplot as plt

PROJECT_ROOT = Path(__file__).resolve().parent.parent
DOC_IMG_DIR = (PROJECT_ROOT / "doc" / "img").resolve()


@dataclass(frozen=True)
class TraceSeries:
    plant_tag: str
    times: list[float]
    targets: list[float]
    outputs: list[float]
    errors: list[float]
    controls: list[float]


def resolve_safe_csv(raw_arg: str) -> Path:
    """Разрешает путь к CSV внутри каталога проекта task_03."""
    candidate = (Path.cwd() / Path(raw_arg)).resolve()
    if os.path.commonpath([str(PROJECT_ROOT), str(candidate)]) != str(PROJECT_ROOT):
        raise ValueError("Путь к CSV должен находиться внутри каталога проекта task_03.")
    if candidate.suffix.lower() != ".csv":
        raise ValueError("Ожидается файл с расширением .csv.")
    if not candidate.is_file():
        raise FileNotFoundError(f"Указанный CSV-файл не найден: {candidate.name}")
    return candidate


def load_trace_series(csv_file: Path) -> TraceSeries:
    """Считывает метаданные объекта и временные ряды из CSV."""
    plant_tag = "Variant 10"
    times: list[float] = []
    targets: list[float] = []
    outputs: list[float] = []
    errors: list[float] = []
    controls: list[float] = []

    raw_lines = csv_file.read_text(encoding="utf-8").splitlines()
    payload: list[str] = []
    for line in raw_lines:
        if line.startswith(("# plant=", "# model=")):
            plant_tag = line.split("=", 1)[1].strip()
        elif not line.startswith("#"):
            payload.append(line)

    for row in csv.DictReader(payload):
        times.append(float(row["time"]))
        targets.append(float(row["setpoint"]))
        outputs.append(float(row["output"]))
        errors.append(float(row["error"]))
        controls.append(float(row["control"]))

    if not times:
        raise ValueError("CSV-файл не содержит отсчётов переходного процесса.")

    return TraceSeries(
        plant_tag=plant_tag,
        times=times,
        targets=targets,
        outputs=outputs,
        errors=errors,
        controls=controls,
    )


def decorate_panel(ax: plt.Axes, y_label: str) -> None:
    """Оформляет сетку, легенду и подпись оси ординат панели."""
    ax.set_ylabel(y_label)
    ax.grid(True, linestyle=":", alpha=0.6)
    ax.legend(loc="best", frameon=True)


def render_plot(csv_file: Path, interactive: bool = True, out_dir: Path = DOC_IMG_DIR) -> Path:
    """Строит двухпанельный график выхода/уставки и управления/ошибки и сохраняет его в doc/img."""
    trace = load_trace_series(csv_file)

    fig, (ax_top, ax_bot) = plt.subplots(2, 1, figsize=(10.0, 6.8), sharex=True)

    ax_top.step(
        trace.times,
        trace.targets,
        where="post",
        linestyle="--",
        color="#334155",
        linewidth=1.6,
        label="Уставка w(t)",
    )
    ax_top.plot(
        trace.times,
        trace.outputs,
        color="#0284c7",
        linewidth=2.1,
        label="Выход объекта y(t)",
    )
    ax_top.set_title(
        f"Переходный процесс САУ с ПИД-регулятором ({trace.plant_tag})",
        fontsize=12,
        fontweight="bold",
    )
    decorate_panel(ax_top, "Температура / выход y(t)")

    ax_bot.plot(
        trace.times,
        trace.controls,
        color="#dc2626",
        linewidth=1.9,
        label="Управление u(t)",
    )
    ax_bot.plot(
        trace.times,
        trace.errors,
        color="#d97706",
        linewidth=1.5,
        linestyle="-.",
        label="Ошибка e(t)",
    )
    ax_bot.axhline(0.0, color="#94a3b8", linewidth=0.9)
    ax_bot.set_xlabel(f"Время t (всего шагов: {len(trace.times)})")
    decorate_panel(ax_bot, "Сигнал u(t), e(t)")

    target_dir = out_dir.resolve()
    target_dir.mkdir(parents=True, exist_ok=True)
    out_png = (target_dir / f"{csv_file.stem}.png").resolve()

    fig.tight_layout()
    fig.savefig(out_png, dpi=150, bbox_inches="tight")
    print(f"График сохранён в img: {out_png}")

    if interactive:
        plt.show()
    else:
        plt.close(fig)
    return out_png


def build_cli_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Построение графика переходного процесса по CSV-файлу в каталог doc/img."
    )
    parser.add_argument(
        "csv_path",
        nargs="?",
        default=str(DOC_IMG_DIR / "pid_result.csv"),
        help="Путь к CSV-файлу траектории (по умолчанию doc/img/pid_result.csv).",
    )
    parser.add_argument(
        "--no-show",
        action="store_true",
        help="Сохранить PNG в doc/img без открытия интерактивного окна Figure.",
    )
    return parser


def main() -> int:
    args = build_cli_parser().parse_args()
    try:
        csv_file = resolve_safe_csv(args.csv_path)
        render_plot(csv_file, interactive=not args.no_show)
        return 0
    except (ValueError, FileNotFoundError, KeyError) as exc:
        print(f"Ошибка обработки траектории: {exc}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
