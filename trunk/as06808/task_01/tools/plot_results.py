"""Построение графиков ЛР №1 по CSV-файлам демонстрационного режима."""

import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

BASE = Path(__file__).resolve().parent.parent
OUT = BASE / "doc" / "figures"

SCENARIOS = [
    ("linear_constant.csv", "Линейная модель 1.8, постоянный сигнал", "linear_constant.png"),
    ("linear_pulse.csv", "Линейная модель 1.8, импульсный сигнал", "linear_pulse.png"),
    ("linear_sine.csv", "Линейная модель 1.8, гармонический сигнал", "linear_sine.png"),
    ("saturated_constant.csv", "Модель с насыщением, постоянный сигнал", "saturated_constant.png"),
    ("cubic_constant.csv", "Кубическая модель 3.6, постоянный сигнал", "cubic_constant.png"),
]


def read_points(path: Path):
    steps, inputs, outputs = [], [], []
    with path.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream, delimiter=";"):
            steps.append(int(row["tau"]))
            inputs.append(float(row["u"]))
            outputs.append(float(row["y"]))
    return steps, inputs, outputs


def draw(csv_name: str, title: str, png_name: str) -> None:
    steps, inputs, outputs = read_points(BASE / csv_name)

    _, axis = plt.subplots(figsize=(8.5, 4.8))
    axis.plot(steps, outputs, color="#1f77b4", linewidth=1.8, label="y(tau)")
    axis.set_xlabel("Шаг tau")
    axis.set_ylabel("Выход y")
    axis.grid(True, alpha=0.3)

    mirror = axis.twinx()
    mirror.plot(steps, inputs, color="#d62728", linewidth=1.2, linestyle="--", label="u(tau)")
    mirror.set_ylabel("Вход u")

    lines = axis.get_lines() + mirror.get_lines()
    axis.legend(lines, [line.get_label() for line in lines], loc="best")
    axis.set_title(title)

    figure = axis.get_figure()
    figure.tight_layout()
    figure.savefig(OUT / png_name, dpi=150)
    plt.close(figure)
    print(f"[ok] {OUT / png_name}")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    for csv_name, title, png_name in SCENARIOS:
        if not (BASE / csv_name).exists():
            print(f"[skip] {csv_name}: нет файла, запустите demo.bat")
            continue
        draw(csv_name, title, png_name)

    # Результат интерактивного прогона (файл result.csv).
    if (BASE / "result.csv").exists():
        draw("result.csv", "Интерактивный прогон", "result_run.png")


if __name__ == "__main__":
    main()
