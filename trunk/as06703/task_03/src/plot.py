#!/usr/bin/env python3
"""Построение графика переходного процесса ПИД-регулятора (вариант 4)."""

import argparse
import csv
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser(description="График ПИД-регулятора")
    parser.add_argument("csv_file", nargs="?", default="results_pid.csv")
    parser.add_argument("--output", dest="output_file", default=None)
    args = parser.parse_args()

    csv_path = Path(args.csv_file).resolve()
    if not csv_path.is_file():
        print(f"Файл результатов не найден: {csv_path}")
        return 1

    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("Не установлена библиотека matplotlib.")
        print("Установите: python -m pip install matplotlib")
        return 1

    plt.rcParams["font.family"] = "DejaVu Sans"
    plt.rcParams["axes.unicode_minus"] = False

    try:
        with csv_path.open("r", encoding="utf-8-sig", newline="") as f:
            reader = csv.DictReader(f)
            rows = list(reader)
    except (OSError, csv.Error) as e:
        print(f"Ошибка чтения CSV: {e}")
        return 1

    if not rows:
        print("В CSV нет данных.")
        return 1

    try:
        step = [int(r["step"]) for r in rows]
        setpoint = [float(r["setpoint"]) for r in rows]
        output = [float(r["output"]) for r in rows]
        control = [float(r["control"]) for r in rows]
    except (KeyError, ValueError) as e:
        print(f"Некорректные данные CSV: {e}")
        return 1

    # Защита от переполнения: обрезаем экстремальные значения для графика
    LIMIT = 1e6
    output = [max(-LIMIT, min(LIMIT, v)) for v in output]
    control = [max(-LIMIT, min(LIMIT, v)) for v in control]

    fig, ax_left = plt.subplots(figsize=(12, 7))
    ax_right = ax_left.twinx()

    line_setpoint, = ax_left.plot(
        step, setpoint,
        color="red", linestyle="--", linewidth=2.0,
        label="Заданная температура",
    )
    line_output, = ax_left.plot(
        step, output,
        color="green", linestyle="-", linewidth=2.5,
        label="Фактическая температура",
    )
    line_control, = ax_right.plot(
        step, control,
        color="blue", linestyle="-", linewidth=2.5,
        label="Управляющее воздействие ПИД-регулятора",
    )

    ax_left.set_xlabel("Номер шага", fontsize=13)
    ax_left.set_ylabel("Температура (°C)", fontsize=13)
    ax_right.set_ylabel("Управляющее воздействие u(t)", fontsize=13)
    ax_left.set_title("Результаты моделирования ПИД-регулятора", fontsize=16, pad=12)

    ax_left.grid(True, linestyle="--", alpha=0.5)

    # Поля по Y, чтобы кривые и подписи не обрезались
    y_min = min(min(setpoint), min(output), 0.0)
    y_max = max(max(setpoint), max(output), 1e-6)
    y_span = max(y_max - y_min, 1e-6)
    ax_left.set_ylim(y_min - 0.05 * y_span, y_max + 0.08 * y_span)

    c_min = min(control)
    c_max = max(control)
    c_span = max(c_max - c_min, 1e-6)
    ax_right.set_ylim(c_min - 0.05 * c_span, c_max + 0.10 * c_span)

    # Подписи прямо у кривых (как на образце)
    n = len(step)
    if n >= 2:
        idx_sp = max(1, int(n * 0.78))
        ax_left.text(
            step[idx_sp],
            setpoint[idx_sp] + 0.02 * y_span,
            "Заданная температура",
            color="red", fontsize=11, ha="left", va="bottom",
            clip_on=True,
        )

        idx_out = max(1, int(n * 0.70))
        ax_left.text(
            step[idx_out],
            output[idx_out] + 0.03 * y_span,
            "Фактическая температура",
            color="green", fontsize=11, ha="left", va="bottom",
            clip_on=True,
        )

        idx_ctrl = max(1, int(n * 0.70))
        ax_right.text(
            step[idx_ctrl],
            control[idx_ctrl] + 0.05 * c_span,
            "Управляющее воздействие",
            color="blue", fontsize=11, ha="left", va="bottom",
            clip_on=True,
        )

    # Легенда внизу справа
    lines = [line_setpoint, line_output, line_control]
    labels = [line.get_label() for line in lines]
    ax_left.legend(lines, labels, loc="lower right", fontsize=11, framealpha=0.95)

    fig.tight_layout()

    out_path = (
        Path(args.output_file).resolve()
        if args.output_file
        else csv_path.with_name("results_plot.png")
    )
    try:
        fig.savefig(out_path, dpi=150, bbox_inches="tight")
        print(f"График сохранён: {out_path}")
    except (OSError, RuntimeError) as e:
        print(f"Не удалось сохранить график: {e}")
        return 1

    print("Открытие окна графика... Закройте окно, чтобы продолжить.")
    try:
        plt.show()
    except Exception as e:
        print(f"Не удалось открыть окно графика: {e}")
    finally:
        plt.close(fig)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())