
import argparse
import csv
import sys
from pathlib import Path

BLUE_COLOR = "tab:blue"
RED_COLOR = "tab:red"


def main() -> int:
    parser = argparse.ArgumentParser(description="График переходного процесса ПИД-регулятора")
    parser.add_argument("csv_file", nargs="?", default="results_pid.csv")
    parser.add_argument("--output", default="results_pid.png")
    args = parser.parse_args()
    csv_path = Path(args.csv_file)

    if not csv_path.is_file():
        print(f"Файл результатов не найден: {csv_path}")
        return 1

    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("Matplotlib не установлен. Выполните: python -m pip install matplotlib")
        return 1

    try:
        with csv_path.open("r", encoding="utf-8-sig", newline="") as file:
            reader = csv.DictReader(file)
            required = {"model", "tau", "setpoint", "y_tau", "error", "u_tau"}

            if not required.issubset(reader.fieldnames or []):
                print("В CSV отсутствуют необходимые столбцы.")
                return 1

            rows = list(reader)

        if not rows:
            print("CSV-файл не содержит данных.")
            return 1

        tau = [int(row["tau"]) for row in rows]
        setpoint = [float(row["setpoint"]) for row in rows]
        output = [float(row["y_tau"]) for row in rows]
        control = [float(row["u_tau"]) for row in rows]

        fig, axis = plt.subplots(figsize=(11, 6.5))

        setpoint_line, = axis.plot(
            tau, setpoint, "--", color="tab:green", linewidth=2,
            label="Заданное значение (уставка)"
        )

        output_line, = axis.plot(
            tau, output, color=BLUE_COLOR, linewidth=2.2,
            label="Фактическая температура / выход объекта y(τ)"
        )

        axis.set_xlabel("Время, шаги τ", fontsize=11)
        axis.set_ylabel(
            "Температура / выходная величина",
            fontsize=11,
            color=BLUE_COLOR
        )
        axis.tick_params(axis="y", labelcolor=BLUE_COLOR)

        axis.set_title(
            f"Переходный процесс ПИД-регулятора\nОбъект управления: {rows[0]['model']}",
            fontsize=13
        )

        axis.grid(True, linestyle=":", alpha=0.75)

        control_axis = axis.twinx()

        control_line, = control_axis.plot(
            tau, control, ":", color=RED_COLOR, linewidth=1.9,
            label="Управляющее воздействие регулятора u(τ)"
        )

        control_axis.set_ylabel(
            "Управляющее воздействие u(τ)",
            fontsize=11,
            color=RED_COLOR
        )
        control_axis.tick_params(axis="y", labelcolor=RED_COLOR)

        lines = [setpoint_line, output_line, control_line]

        axis.legend(
            lines,
            [line.get_label() for line in lines],
            loc="best",
            fontsize=9,
            framealpha=0.95
        )

        fig.tight_layout()

        image_path = Path(args.output)
        fig.savefig(image_path, dpi=180, bbox_inches="tight")

        print(f"График сохранён: {image_path.resolve()}")

        plt.show()
        plt.close(fig)

        return 0

    except (OSError, csv.Error, ValueError, KeyError) as error:
        print(f"Ошибка построения графика: {error}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
