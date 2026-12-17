"""Построение графиков лабораторной работы №1 по CSV-файлам.

Запуск из корня проекта:
    py src/plot_results.py --no-show

Скрипт использует только стандартный csv и Matplotlib; pandas не требуется.
"""

from __future__ import annotations

import argparse
import csv
from pathlib import Path

MODEL_TITLES = {
    "model_1_7": "Модель 1.7 — линейная с памятью входа",
    "model_2_9": "Модель 2.9 — корневая модуляция",
    "model_3_1": "Модель 3.1 — затухание по Эйлеру",
}
MODEL_ORDER = list(MODEL_TITLES)
SIGNAL_TITLES = {
    "step": "Ступенчатое",
    "impulse": "Импульсное",
    "harmonic": "Гармоническое",
}
SIGNAL_ORDER = list(SIGNAL_TITLES)


def read_trace(path: Path) -> dict[str, list[float]]:
    with path.open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    if not rows:
        raise ValueError(f"Нет отсчётов в {path}")
    return {
        "step": [float(row["step"]) for row in rows],
        "u": [float(row["u"]) for row in rows],
        "y": [float(row["y"]) for row in rows],
    }


def split_name(file_name: str) -> tuple[str, str]:
    model, signal = file_name[:-4].rsplit("_", 1)
    return model, signal


def draw(axis, trace: dict[str, list[float]], title: str) -> None:
    axis.plot(trace["step"], trace["y"], color="#17659a", linewidth=2,
              marker="o", markersize=3, label="Выход y(t+1)")
    axis.plot(trace["step"], trace["u"], color="#c46a1b", linewidth=1.6,
              linestyle="--", marker="s", markersize=2.5, label="Вход u(t)")
    axis.set_title(title, fontsize=10, fontweight="bold")
    axis.set_xlabel("Номер такта t")
    axis.set_ylabel("Значение")
    axis.grid(True, color="#e1e8ef", linewidth=0.8)
    axis.spines["top"].set_visible(False)
    axis.spines["right"].set_visible(False)
    axis.legend(loc="best", fontsize=8)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input-dir", type=Path, default=None,
                        help="каталог с CSV (по умолчанию <проект>/doc)")
    parser.add_argument("--no-show", action="store_true",
                        help="не открывать окно, только сохранить PNG")
    args = parser.parse_args()

    project_root = Path(__file__).resolve().parent.parent
    results_dir = args.input_dir or (project_root / "doc")

    try:
        import matplotlib
        if args.no_show:
            matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        print("[ERROR] Matplotlib не установлен.")
        print("        Установите: py -m pip install matplotlib")
        return 1

    plt.rcParams["font.family"] = "DejaVu Sans"

    list_path = results_dir / "last_run.txt"
    if list_path.exists():
        with list_path.open(encoding="utf-8") as stream:
            csv_names = [line.strip() for line in stream if line.strip()]
    else:
        csv_names = sorted(path.name for path in results_dir.glob("model_*_*.csv"))

    csv_names = [name for name in csv_names if (results_dir / name).exists()]
    if not csv_names:
        print(f"[ERROR] В каталоге {results_dir} нет CSV-файлов.")
        print("        Сначала запустите ControlModels --all.")
        return 1

    traces: dict[str, dict[str, list[float]]] = {}
    for name in csv_names:
        model, signal = split_name(name)
        if model not in MODEL_TITLES or signal not in SIGNAL_TITLES:
            continue
        trace = read_trace(results_dir / name)
        traces[name] = trace

        figure, axis = plt.subplots(figsize=(8.6, 5.2), layout="constrained")
        draw(axis, trace, f"{MODEL_TITLES[model]} — {SIGNAL_TITLES[signal]} воздействие")
        png_path = results_dir / name.replace(".csv", ".png")
        figure.savefig(png_path, dpi=150, facecolor="white")
        plt.close(figure)
        print(f"[OK] График сохранён: {png_path}")

    present_models = [m for m in MODEL_ORDER if any(split_name(n)[0] == m for n in traces)]
    present_signals = [s for s in SIGNAL_ORDER if any(split_name(n)[1] == s for n in traces)]
    if present_models and present_signals:
        figure, axes = plt.subplots(
            len(present_models), len(present_signals),
            figsize=(5.2 * len(present_signals), 3.8 * len(present_models)),
            squeeze=False, layout="constrained",
        )
        for row, model in enumerate(present_models):
            for column, signal in enumerate(present_signals):
                axis = axes[row][column]
                name = f"{model}_{signal}.csv"
                if name in traces:
                    draw(axis, traces[name],
                         f"{MODEL_TITLES[model]}\n{SIGNAL_TITLES[signal]} воздействие")
                else:
                    axis.axis("off")
        figure.suptitle("Вариант 7: переходные процессы", fontsize=15,
                        fontweight="bold")
        summary_path = results_dir / "simulation_results.png"
        figure.savefig(summary_path, dpi=130, facecolor="white")
        plt.close(figure)
        print(f"[OK] Сводный график сохранён: {summary_path}")

    if not args.no_show:
        plt.show()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
