"""Build plots from CSV files exported by the task_03 C++ application.

Expected CSV columns:
    step,time,setpoint,open_loop_temperature,temperature,error,control,disturbance

Run from the task_03 project root:
    python src/plot_result.py

Generated PNG files are saved to doc/img with the prefix ``actual_``.
This script does not create synthetic data; it only reads existing CSV files.
"""

from __future__ import annotations

import argparse
import csv
import math
import re
import sys
from pathlib import Path
from typing import Any

try:
    import matplotlib.pyplot as plt
except ImportError:
    print(
        "Не найдена библиотека matplotlib. Установите её командой:\n"
        "python -m pip install matplotlib",
        file=sys.stderr,
    )
    raise SystemExit(1)


PROJECT_DIR = Path(__file__).resolve().parents[1]
DEFAULT_RESULTS_DIR = PROJECT_DIR / "build" / "results"
IMAGE_DIR = PROJECT_DIR / "doc" / "img"
REQUIRED_COLUMNS = (
    "step",
    "time",
    "setpoint",
    "open_loop_temperature",
    "temperature",
    "error",
    "control",
    "disturbance",
)


def load_csv(path: Path) -> dict[str, list[float]]:
    """Read and validate one simulation result CSV file."""
    columns: dict[str, list[float]] = {name: [] for name in REQUIRED_COLUMNS}

    with path.open("r", encoding="utf-8-sig", newline="") as csv_file:
        reader = csv.DictReader(csv_file)
        if reader.fieldnames is None:
            raise ValueError("CSV-файл не содержит заголовка.")

        missing = [name for name in REQUIRED_COLUMNS if name not in reader.fieldnames]
        if missing:
            raise ValueError(
                "В CSV отсутствуют обязательные столбцы: " + ", ".join(missing)
            )

        for row_number, row in enumerate(reader, start=2):
            if not row or all(value is None or not value.strip() for value in row.values()):
                continue

            for name in REQUIRED_COLUMNS:
                raw_value = row.get(name)
                if raw_value is None or not raw_value.strip():
                    raise ValueError(
                        f"Пустое значение в столбце '{name}', строка {row_number}."
                    )
                try:
                    value = float(raw_value.replace(",", "."))
                except ValueError as error:
                    raise ValueError(
                        f"Некорректное число в столбце '{name}', строка {row_number}: "
                        f"{raw_value!r}."
                    ) from error

                if not math.isfinite(value):
                    raise ValueError(
                        f"Неконечное значение в столбце '{name}', строка {row_number}."
                    )
                columns[name].append(value)

    if not columns["time"]:
        raise ValueError("В CSV нет строк с данными.")

    # Keep every data series aligned if the input rows were not ordered by time.
    order = sorted(range(len(columns["time"])), key=columns["time"].__getitem__)
    return {
        name: [values[index] for index in order]
        for name, values in columns.items()
    }


def safe_filename(value: str) -> str:
    """Convert a CSV stem to a safe filename component."""
    cleaned = re.sub(r"[^A-Za-zА-Яа-яЁё0-9._-]+", "_", value).strip("._-")
    return cleaned or "simulation"


def create_plot(csv_path: Path, data: dict[str, list[float]]) -> Path:
    """Create and save a two-panel plot for one real simulation."""
    times = data["time"]
    figure, (output_axis, control_axis) = plt.subplots(
        2,
        1,
        figsize=(11, 7),
        sharex=True,
        gridspec_kw={"height_ratios": [2, 1]},
    )

    output_axis.plot(
        times,
        data["temperature"],
        label="С регулятором",
        linewidth=2,
    )
    output_axis.plot(
        times,
        data["open_loop_temperature"],
        label="Без регулятора",
        linewidth=1.8,
    )
    output_axis.plot(
        times,
        data["setpoint"],
        linestyle="--",
        label="Заданное значение",
        linewidth=1.5,
    )
    output_axis.set_title(f"Результаты моделирования: {csv_path.stem}")
    output_axis.set_ylabel("Выход объекта")
    output_axis.grid(True, alpha=0.3)
    output_axis.legend()

    control_axis.step(
        times,
        data["control"],
        where="post",
        label="Управляющее воздействие u(t)",
        linewidth=1.7,
    )
    control_axis.set_xlabel("Время, с")
    control_axis.set_ylabel("u(t)")
    control_axis.grid(True, alpha=0.3)
    control_axis.legend()

    figure.tight_layout()
    IMAGE_DIR.mkdir(parents=True, exist_ok=True)
    output_path = IMAGE_DIR / f"actual_{safe_filename(csv_path.stem)}.png"
    figure.savefig(output_path, dpi=160, bbox_inches="tight")
    plt.close(figure)
    return output_path


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Построение графиков по CSV-результатам C++-программы."
    )
    parser.add_argument(
        "--results-dir",
        type=Path,
        default=DEFAULT_RESULTS_DIR,
        help="Папка с CSV-файлами (по умолчанию build/results).",
    )
    return parser.parse_args()


def main() -> int:
    args: Any = parse_arguments()
    results_dir: Path = args.results_dir

    if not results_dir.is_dir():
        print(f"Папка с результатами не найдена: {results_dir}")
        print("Сначала запустите C++-программу и выполните моделирование.")
        return 0

    csv_files = sorted(results_dir.glob("*.csv"))
    if not csv_files:
        print(f"В папке {results_dir} пока нет CSV-файлов.")
        print("Сначала запустите C++-программу и выполните моделирование.")
        return 0

    generated = 0
    for csv_path in csv_files:
        try:
            data = load_csv(csv_path)
            image_path = create_plot(csv_path, data)
            generated += 1

            final_error = data["error"][-1]
            print(
                f"График создан: {image_path}\n"
                f"  Конечный выход: {data['temperature'][-1]:.6f}\n"
                f"  Конечная ошибка: {final_error:.6f}"
            )
        except (OSError, ValueError) as error:
            print(f"Не удалось обработать {csv_path.name}: {error}", file=sys.stderr)

    if generated == 0:
        print("Не удалось построить графики: нет подходящих CSV-файлов.")
        return 1

    print(f"\nГотово. Создано графиков: {generated}. Папка: {IMAGE_DIR}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
