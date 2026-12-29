import csv
import math
import re
import sys
from pathlib import Path

import matplotlib.pyplot as plt

EXPERIMENT_CSV = "experiment.csv"
RESULTS_CSV = "results.csv"

DEFAULT_DT = 1.0
KIND_EPS = 1e-12


def find_source() -> Path:
    if len(sys.argv) > 1:
        return Path(sys.argv[1])

    here = Path(__file__).resolve()
    candidates = [
        Path.cwd() / EXPERIMENT_CSV,
        Path.cwd() / RESULTS_CSV,
        here.parent / EXPERIMENT_CSV,
        here.parent / RESULTS_CSV,
        here.parent.parent / "doc" / EXPERIMENT_CSV,
        here.parent.parent / RESULTS_CSV,
    ]
    return next((p for p in candidates if p.is_file()), candidates[0])


def load_rows(source: Path):
    if not source.is_file():
        print(f"Файл результатов не найден: {source}")
        raise SystemExit(1)

    with source.open("r", encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f))

    if not rows:
        raise ValueError("В файле нет результатов.")

    return rows


def to_float(row, key, default=0.0):
    raw = row.get(key, "")
    if raw is None or raw == "" or str(raw).lower() == "nan":
        return float("nan")
    try:
        return float(str(raw).replace(",", "."))
    except ValueError:
        return default


def parse_dt(rows):
    dt = to_float(rows[0], "dt", DEFAULT_DT)
    if math.isnan(dt) or dt <= 0:
        return DEFAULT_DT
    return dt


def detect_kind(ki, kd) -> str:
    if kd > KIND_EPS:
        return "ПИД-регулятор"
    if ki > KIND_EPS:
        return "ПИ-регулятор"
    return "П-регулятор"


def save_plot(source: Path, setpoint, model_code: str, fig) -> None:
    code = re.sub(r"[^a-zA-Z0-9]+", "_", (model_code or "model").lower()).strip("_")
    w = setpoint[-1] if setpoint else float("nan")

    if math.isnan(w):
        sp_tag = "na"
    else:
        sp_tag = f"{w:.1f}".replace(".", "_").replace("-", "m")

    image = source.parent / f"{code}_pid_w{sp_tag}.png"
    fig.savefig(image, dpi=160)
    print(f"График сохранён: {image}")
    plt.show()


def main():
    source = find_source()
    rows = load_rows(source)
    dt = parse_dt(rows)

    time = [int(r["tau"]) * dt for r in rows]
    setpoint = [to_float(r, "setpoint") for r in rows]
    control = [to_float(r, "control") for r in rows]
    output = [to_float(r, "output") for r in rows]

    kp = to_float(rows[0], "kp", 0.0)
    ki = to_float(rows[0], "ki", 0.0)
    kd = to_float(rows[0], "kd", 0.0)
    model_code = rows[0].get("model_code", "") or ""
    model_name = rows[0].get("model_name", "")

    kind = detect_kind(ki, kd)

    fig, ax1 = plt.subplots(figsize=(11, 6.5))
    ax2 = ax1.twinx()

    line1, = ax1.plot(time, setpoint, color="red", linestyle="--",
                      linewidth=2.0, label="Заданная величина (цель w)")
    line2, = ax1.plot(time, output, color="green",
                      linewidth=2.2, label="Выход y(t) с регулятором")
    line3, = ax2.plot(time, control, color="blue",
                      linewidth=2.0, label="Управляющее воздействие u(t)")

    ax1.set_xlabel("Время t")
    ax1.set_ylabel("Выход y(t)")
    ax2.set_ylabel("Управление u(t)")
    ax1.set_title(f"{kind}. K = {kp:g}, T = {ki:g}, T_D = {kd:g}\n"
                  f"{model_code + ' — ' if model_code else ''}{model_name}")
    ax1.grid(True, linestyle=":", linewidth=1.0, color="black", alpha=0.75)

    lines = [line1, line2, line3]
    ax1.legend(lines, [l.get_label() for l in lines], loc="lower right", fontsize=10)

    fig.tight_layout()
    save_plot(source, setpoint, model_code, fig)


if __name__ == "__main__":
    main()