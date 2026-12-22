import csv
import sys
from pathlib import Path

import matplotlib.pyplot as plt


def main():
    csv_path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("pid_result.csv")
    if not csv_path.is_file():
        raise SystemExit(f"CSV-файл не найден: {csv_path.resolve()}")

    with csv_path.open(newline="", encoding="utf-8") as file:
        rows = list(csv.DictReader(file))

    if not rows:
        raise SystemExit("CSV не содержит данных.")

    time = [float(row["time"]) for row in rows]
    setpoint = [float(row["setpoint"]) for row in rows]
    output = [float(row["output"]) for row in rows]
    control = [float(row["control"]) for row in rows]

    fig, axis = plt.subplots(figsize=(11, 6))
    axis.plot(time, setpoint, "--", label="Заданное значение w(t)")
    axis.plot(time, output, label="Выход объекта y(t)")
    axis.set_xlabel("Время")
    axis.set_ylabel("Регулируемая величина")
    axis.grid(True, alpha=0.3)
    axis.legend(loc="upper left")

    control_axis = axis.twinx()
    control_axis.plot(time, control, alpha=0.6, label="Управление u(t)")
    control_axis.set_ylabel("Управляющее воздействие")
    control_axis.legend(loc="upper right")

    fig.tight_layout()
    image_path = csv_path.with_suffix(".png")
    fig.savefig(image_path, dpi=160)
    print(f"График сохранен: {image_path.resolve()}", flush=True)

    plt.show()


if __name__ == "__main__":
    main()
