"""Build PNG transition plots from the C++ simulation CSV files."""
import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

def read_data(path):
    with Path(path).open(encoding="utf-8", newline="") as stream:
        return [{key: float(value) for key, value in row.items()}
                for row in csv.DictReader(stream, delimiter=";")]

def plot_transition(csv_path, output, title):
    rows = read_data(csv_path)
    if not rows:
        raise ValueError("Empty simulation CSV")
    t = [r["t"] for r in rows]
    fig, ax = plt.subplots(figsize=(9.6, 4.8), layout="constrained")
    ax.plot(t, [r["g"] for r in rows], color="#374151", linestyle="--", label="Задание g(t)")
    ax.plot(t, [r["y_open"] for r in rows], color="#218739", linewidth=1.8, linestyle="--", label="Объект без регулятора")
    ax.plot(t, [r["y"] for r in rows], color="#1558bd", linewidth=1.8, label="Выход y(t)")
    ax.set(xlabel="Время t, усл. ед.", ylabel="Выходная величина", title=title)
    ax.grid(alpha=0.23)
    second = ax.twinx()
    # u is applied during [t[k-1], t[k]); plot its previous-interval values.
    second.stairs([r["u"] for r in rows[1:]], t, baseline=None,
                  color="#c83232", linewidth=1.3, alpha=0.85, label="Управление u(t)")
    second.set_ylabel("Управляющий сигнал", color="#c83232")
    second.tick_params(axis="y", labelcolor="#c83232")
    lines, labels = ax.get_legend_handles_labels()
    lines2, labels2 = second.get_legend_handles_labels()
    fig.legend(lines + lines2, labels + labels2, loc="outside lower center",
               ncol=4, fontsize=9, frameon=False)
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=145, facecolor="white")
    plt.close(fig)

REPORT_TITLES = {
    "p": "Модель 2.8 — П-регулятор (Kp=1; g=0,5)",
    "pi_slow": "Модель 2.8 — ПИ-регулятор (Ki=0,2; g=0,5)",
    "pi": "Модель 2.8 — ПИ-регулятор (Ki=0,5; g=0,5)",
    "pid_g0_5": "Модель 2.8 — ПИД-регулятор (g=0,5)",
    "pid_g0_35": "Модель 2.8 — ПИД-регулятор (g=0,35)",
    "pid_g0_45": "Модель 2.8 — ПИД-регулятор (g=0,45)",
    "linear_g0_5": "Модель 1.4 — ограниченное управление (g=0,5)",
    "diff_g1": "Модель 3.2 — ПИД-регулятор (g=1)",
    "diff_g3": "Модель 3.2 — ПИД-регулятор (g=3)",
    "diff_g5": "Модель 3.2 — ПИД-регулятор (g=5)",
}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv_path", nargs="?", type=Path)
    parser.add_argument("--report", nargs=2, metavar=("DATA_DIR", "IMAGE_DIR"), type=Path)
    args = parser.parse_args()
    if args.report:
        data, images = args.report
        for name, title in REPORT_TITLES.items():
            plot_transition(data / f"{name}.csv", images / f"{name}.png", title)
    elif args.csv_path:
        plot_transition(args.csv_path, args.csv_path.with_suffix(".png"), "Переходный процесс САУ")
    else:
        parser.error("specify CSV or --report DATA_DIR IMAGE_DIR")

if __name__ == "__main__":
    main()
