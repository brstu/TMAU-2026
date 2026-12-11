#!/usr/bin/env python3

from __future__ import annotations

import csv
import os
import sys
from pathlib import Path

import matplotlib.pyplot as plt

LABEL_TIME = "Время t, с"
LABEL_OUTPUT = "Регулируемая величина y(t), °C"
LABEL_CONTROL = "Управляющее воздействие u(t)"


def resolve_safe_csv(raw_arg: str) -> Path:
    """Разрешает путь к CSV только внутри текущего рабочего каталога."""
    base_dir = Path.cwd().resolve()
    candidate = (base_dir / Path(raw_arg)).resolve()
    if os.path.commonpath([str(base_dir), str(candidate)]) != str(base_dir):
        raise ValueError("Путь к CSV должен находиться внутри рабочей директории проекта.")
    if candidate.suffix.lower() != ".csv":
        raise ValueError("Ожидается файл с расширением .csv.")
    if not candidate.is_file():
        raise FileNotFoundError("Указанный CSV-файл не найден.")
    return candidate


def read_trace_rows(csv_file: Path) -> tuple[str, list[float], list[float], list[float], list[float]]:
    """Читает заголовок и числовые колонки из CSV-файла симуляции."""
    plant_tag = "Variant 10"
    times: list[float] = []
    targets: list[float] = []
    outputs: list[float] = []
    controls: list[float] = []

    with csv_file.open("r", encoding="utf-8", newline="") as fh:
        lines = fh.readlines()

    data_lines: list[str] = []
    for raw in lines:
        if raw.startswith("# plant="):
            plant_tag = raw.split("=", 1)[1].strip()
        elif not raw.startswith("#"):
            data_lines.append(raw)

    reader = csv.DictReader(data_lines)
    for row in reader:
        times.append(float(row["time"]))
        targets.append(float(row["setpoint"]))
        outputs.append(float(row["output"]))
        controls.append(float(row["control"]))

    return plant_tag, times, targets, outputs, controls


def render_plot(csv_file: Path) -> Path:
    """Строит двухпанельный график выхода y(t) и управления u(t)."""
    plant_tag, times, targets, outputs, controls = read_trace_rows(csv_file)

    fig, (ax_top, ax_bot) = plt.subplots(2, 1, figsize=(9, 6), sharex=True)
    ax_top.plot(times, targets, "--", color="#64748b", linewidth=1.6, label="Уставка w(t)")
    ax_top.plot(times, outputs, "-", color="#0284c7", linewidth=2.2, label="Выход y(t)")
    ax_top.set_ylabel(LABEL_OUTPUT)
    ax_top.set_title(f"Переходный процесс в САУ ({plant_tag})")
    ax_top.grid(True, linestyle=":", alpha=0.6)
    ax_top.legend(loc="best")

    ax_bot.step(times, controls, where="post", color="#ea580c", linewidth=1.8, label="Управление u(t)")
    ax_bot.set_xlabel(LABEL_TIME)
    ax_bot.set_ylabel(LABEL_CONTROL)
    ax_bot.grid(True, linestyle=":", alpha=0.6)
    ax_bot.legend(loc="best")

    out_png = (csv_file.parent / f"{csv_file.stem}.png").resolve()
    fig.tight_layout()
    fig.savefig(out_png, dpi=150)
    plt.close(fig)
    return out_png


def main() -> int:
    if len(sys.argv) < 2:
        print("Использование: python plot_trace.py <trace.csv>")
        return 1
    try:
        csv_file = resolve_safe_csv(sys.argv[1])
        out_png = render_plot(csv_file)
        print(f"График сохранён: {out_png}")
        return 0
    except (ValueError, FileNotFoundError, KeyError) as exc:
        print(f"Ошибка обработки траектории: {exc}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
