"""Строит графики переходных процессов для отчёта практической работы №3.

Запуск:
    python src/plot.py results.csv result.png "Заголовок"
    python src/plot.py --examples doc/img

При разборе одного CSV рисуются выход объекта с регулятором (синий),
выход без регулятора (зелёный) и управляющее воздействие (красный).
В режиме --examples графики для отчёта сохраняются в указанный каталог.
"""
import csv
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def read_csv(path):
    """Читает CSV и возвращает словарь колонок."""
    data = {"t": [], "w": [], "e": [], "u": [], "y": [], "y_open": []}
    with open(path, "r", encoding="utf-8") as file:
        for row in csv.DictReader(file):
            for key in data:
                data[key].append(float(row[key]))
    return data


def draw(data, title, png_path):
    """Рисует один переходный процесс и сохраняет PNG."""
    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(9.5, 7.0), sharex=True)

    ax_y.plot(data["t"], data["y_open"], color="#1a9850", linewidth=1.6,
              label="объект без регулятора")
    ax_y.plot(data["t"], data["y"], color="#1f4fd8", linewidth=2.0,
              label="y(t) с регулятором")
    ax_y.axhline(data["w"][0], color="black", linewidth=0.9, linestyle="--",
                 label=f"w = {data['w'][0]:g}")
    ax_y.set_ylabel("выход y")
    ax_y.grid(True, linestyle=":", linewidth=0.8)
    ax_y.legend(loc="best", fontsize=9)

    ax_u.plot(data["t"], data["u"], color="#d62728", linewidth=1.6,
              label="u(t)")
    ax_u.set_xlabel("t")
    ax_u.set_ylabel("управление u")
    ax_u.grid(True, linestyle=":", linewidth=0.8)
    ax_u.legend(loc="best", fontsize=9)

    fig.suptitle(title)
    fig.tight_layout()
    fig.savefig(png_path, dpi=130)
    plt.close(fig)
    print(f"Сохранено: {png_path}")


def main():
    """Точка входа скрипта."""
    if len(sys.argv) >= 3 and sys.argv[1] == "--examples":
        source = sys.argv[2]
        examples = [
            ("model14_w1.csv", "Model 1.4, w = 1"),
            ("model14_w2.csv", "Model 1.4, w = 2"),
            ("model26_w1.csv", "Model 2.6, w = 1"),
            ("model26_w2.csv", "Model 2.6, w = 2"),
            ("model38_w2.csv", "Model 3.8, w = 2"),
            ("model38_w5.csv", "Model 3.8, w = 5"),
            ("tuning14_p.csv", "Model 1.4: П-регулятор"),
            ("tuning14_pi.csv", "Model 1.4: ПИ-регулятор"),
            ("tuning14_pid.csv", "Model 1.4: ПИД-регулятор"),
            ("tuning_p.csv", "Model 3.8: П-регулятор"),
            ("tuning_pi.csv", "Model 3.8: ПИ-регулятор"),
            ("tuning_pid.csv", "Model 3.8: ПИД-регулятор"),
            ("tuning26_p.csv", "Model 2.6: П-регулятор"),
            ("tuning26_pi.csv", "Model 2.6: ПИ-регулятор"),
            ("tuning26_pid.csv", "Model 2.6: ПИД-регулятор"),
            ("modeb_model14_w2_eps10.csv", "Model 1.4: режим Б, eps = 0.1"),
            ("modeb_model26_w1_eps10.csv", "Model 2.6: режим Б, eps = 0.1"),
            ("modeb_model38_w2_eps10.csv", "Model 3.8: режим Б, eps = 0.1"),
        ]
        os.makedirs(source, exist_ok=True)
        for name, title in examples:
            csv_path = os.path.join("build", "examples", name)
            if os.path.exists(csv_path):
                draw(read_csv(csv_path), title,
                     os.path.join(source, name.replace(".csv", ".png")))
        return

    csv_path = sys.argv[1] if len(sys.argv) > 1 else "results.csv"
    png_path = sys.argv[2] if len(sys.argv) > 2 else "results.png"
    title = sys.argv[3] if len(sys.argv) > 3 else "Переходный процесс"
    draw(read_csv(csv_path), title, png_path)


if __name__ == "__main__":
    main()
