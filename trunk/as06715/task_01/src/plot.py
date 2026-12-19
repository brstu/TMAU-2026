import csv
import re
import sys
from pathlib import Path

import matplotlib.pyplot as plt


def main():
    source = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).with_name("experiment.csv")
    with source.open("r", encoding="utf-8-sig", newline="") as file:
        rows = list(csv.DictReader(file))
    if not rows:
        raise ValueError("В файле нет результатов для построения графика.")

    tau = [int(row["tau"]) for row in rows]
    output = [float(row["y"]) for row in rows]
    input_rows = [row for row in rows if row["u"].strip()]
    input_tau = [int(row["tau"]) for row in input_rows]
    input_values = [float(row["u"]) for row in input_rows]

    model_code = rows[0]["model_code"]
    model_name = rows[0]["model_name"]
    signal_name = rows[0]["signal_name"]

    fig, axes = plt.subplots(2, 1, figsize=(10, 7), sharex=True, layout="constrained")
    fig.suptitle(f"{model_code} — {model_name}\nВходное воздействие: {signal_name}")

    axes[0].plot(tau, output, marker="o", markersize=3, label="Выход y(τ)")
    axes[0].set_title(f"Выходной процесс — {model_code}")
    axes[0].set_ylabel("y(τ)")
    axes[0].grid(True)
    axes[0].legend()

    axes[1].step(input_tau, input_values, where="post", label=f"Вход u(τ): {signal_name}")
    axes[1].set_title("Входное воздействие")
    axes[1].set_xlabel("Номер шага τ")
    axes[1].set_ylabel("u(τ)")
    axes[1].grid(True)
    axes[1].legend()

    code = re.sub(r"[^a-zA-Z0-9]+", "_", model_code.lower()).strip("_")
    signal_codes = {"Ступенчатое": "step", "Импульсное": "impulse", "Гармоническое": "harmonic"}
    image = source.parent / f"{code}_{signal_codes.get(signal_name, 'input')}.png"
    fig.savefig(image, dpi=160)
    print(f"График сохранён: {image}")
    plt.show()


if __name__ == "__main__":
    main()
