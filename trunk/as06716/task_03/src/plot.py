"""Plot a transient process from results.csv (written by task_03_as06716).

Usage: python plot.py [results.csv] [--no-show]
The figure is saved to doc/images/<model>_g<setpoint>.png
"""
import csv
import re
import sys
from pathlib import Path

import matplotlib.pyplot as plt


DOC_DIR = Path(__file__).resolve().parent.parent / "doc"


def load(path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    csv_path = Path(args[0]) if args else DOC_DIR / "results.csv"

    rows = load(csv_path)
    model = rows[0]["model"]
    g = float(rows[0]["g"])
    t = [float(row["t"]) for row in rows]
    y = [float(row["y"]) for row in rows]
    u = [float(row["u"]) for row in rows]

    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(9, 6), sharex=True,
                                     gridspec_kw={"height_ratios": [2, 1]})
    ax_y.plot(t, y, color="blue", label="y(t)")
    ax_y.axhline(g, color="gray", linestyle="--", label="g")
    ax_y.set_ylabel("y")
    ax_y.set_title(f"{model}, g = {g:g}")
    ax_y.grid(True)
    ax_y.legend()

    ax_u.plot(t, u, color="red", label="u(t)")
    ax_u.set_xlabel("t")
    ax_u.set_ylabel("u")
    ax_u.grid(True)
    ax_u.legend()
    fig.tight_layout()

    name = re.sub(r"\W+", "_", f"{model}_g{g:g}").strip("_")
    output = DOC_DIR / "images" / f"{name}.png"
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=130)
    print(f"Plot saved to {output}")
    if "--no-show" not in sys.argv:
        plt.show()


if __name__ == "__main__":
    main()
