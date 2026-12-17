"""Графики по csv-файлам программы sim_task_02 (столбцы tau, u, y).

    python plot.py файл.csv [файл.csv ...] [--show]

Рисунок каждого файла сохраняется рядом с ним в подкаталоге plots; с ключом --show
графики дополнительно открываются в окнах (не более MAX_WINDOWS сразу).
"""
import argparse
import csv
import sys
from pathlib import Path

import matplotlib

MAX_WINDOWS = 6


def read_samples(path):
    """Возвращает списки tau, u, y из csv-файла."""
    tau, inputs, outputs = [], [], []
    with path.open(newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            tau.append(int(row["tau"]))
            inputs.append(float(row["u"]))
            outputs.append(float(row["y"]))
    return tau, inputs, outputs


def draw(path, pyplot):
    """Строит график одного файла и возвращает рисунок и путь к png."""
    tau, inputs, outputs = read_samples(path)
    figure, axes = pyplot.subplots(figsize=(8, 4))
    axes.step(tau, inputs, where="post", color="tab:orange", label="u(τ)")
    axes.plot(tau, outputs, "o-", markersize=3, color="tab:blue", label="y(τ)")
    axes.set_title(path.stem)
    axes.set_xlabel("τ")
    axes.grid(alpha=0.3)
    axes.legend()
    figure.tight_layout()

    folder = path.parent / "plots"
    folder.mkdir(exist_ok=True)
    image = folder / f"{path.stem}.png"
    figure.savefig(image, dpi=120)
    return figure, image


def main():
    parser = argparse.ArgumentParser(description="Графики результатов моделирования")
    parser.add_argument("files", nargs="+", type=Path, help="csv-файлы с результатами")
    parser.add_argument("--show", action="store_true", help="показать графики в окнах")
    args = parser.parse_args()

    missing = [str(path) for path in args.files if not path.is_file()]
    if missing:
        sys.exit("Файлы не найдены: " + ", ".join(missing))

    if not args.show:
        matplotlib.use("Agg")
    import matplotlib.pyplot as pyplot

    windows = args.show and len(args.files) <= MAX_WINDOWS
    for path in args.files:
        figure, image = draw(path, pyplot)
        print(f"График сохранён: {image}")
        if not windows:
            pyplot.close(figure)
    if windows:
        pyplot.show()


if __name__ == "__main__":
    main()
