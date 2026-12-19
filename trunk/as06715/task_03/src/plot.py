import csv
import re
import sys
from pathlib import Path

import matplotlib.pyplot as plt


def main():
    if len(sys.argv) > 1:
        source = Path(sys.argv[1])
    else:
        here = Path(__file__).resolve()
        candidates = [
            Path.cwd() / "experiment.csv",
            Path.cwd() / "results.csv",
            here.parent / "experiment.csv",
            here.parent / "results.csv",
            here.parent.parent / "doc" / "experiment.csv",
            here.parent.parent / "results.csv",
        ]
        source = next((p for p in candidates if p.is_file()), candidates[0])

    if not source.is_file():
        print(f"Файл результатов не найден: {source}")
        raise SystemExit(1)

    with source.open("r", encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        raise ValueError("В файле нет результатов.")

    def val(row, key, default=0.0):
        raw = row.get(key, "")
        if raw is None or raw == "" or str(raw).lower() == "nan":
            return float("nan")
        try:
            return float(str(raw).replace(",", "."))
        except ValueError:
            return default

    dt = val(rows[0], "dt", 1.0)
    if dt != dt or dt <= 0:
        dt = 1.0

    time     = [int(r["tau"]) * dt for r in rows]
    setpoint = [val(r, "setpoint") for r in rows]
    control  = [val(r, "control") for r in rows]
    output   = [val(r, "output") for r in rows]

    kp = val(rows[0], "kp", 0.0)
    ki = val(rows[0], "ki", 0.0)
    kd = val(rows[0], "kd", 0.0)
    model_code = rows[0].get("model_code", "") or ""
    model_name = rows[0].get("model_name", "")

    if kd > 1e-12:
        kind = "ПИД-регулятор"
    elif ki > 1e-12:
        kind = "ПИ-регулятор"
    else:
        kind = "П-регулятор"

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

    code = re.sub(r"[^a-zA-Z0-9]+", "_", (model_code or "model").lower()).strip("_")
    w = setpoint[-1] if setpoint else float("nan")
    sp_tag = f"{w:.1f}".replace(".", "_").replace("-", "m") if w == w else "na"
    image = source.parent / f"{code}_pid_w{sp_tag}.png"
    fig.savefig(image, dpi=160)
    print(f"График сохранён: {image}")
    plt.show()


if __name__ == "__main__":
    main()