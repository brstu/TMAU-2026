"""Build plots from CSV files exported by the task_03 C++ application.

Expected CSV columns:
    step,time,setpoint,open_loop_temperature,temperature,error,control,disturbance

Run from the task_03 project root:
    python src/plot_result.py

Generated PNG files are saved to doc/img with the prefix ``actual_``.
This script only reads existing CSV files and never creates synthetic data.
"""

from __future__ import annotations

import argparse
import csv
import math
import re
import sys
from pathlib import Path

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


def validate_csv_header(fieldnames: list[str] | None) -> None:
    """Validate the presence of the CSV header and all required columns."""
    if fieldnames is None:
        raise ValueError("CSV-файл не содержит заголовка.")

    missing_columns = [
        column for column in REQUIRED_COLUMNS if column not in fieldnames
    ]

    if missing_columns:
        missing_text = ", ".join(missing_columns)
        raise ValueError(
            "В CSV отсутствуют обязательные столбцы: " + missing_text
        )


def parse_numeric_cell(
    raw_value: str | None,
    column_name: str,
    row_number: int,
) -> float:
    """Parse one CSV cell and reject empty, invalid, or non-finite values."""
    if raw_value is None or not raw_value.strip():
        raise ValueError(
            f"Пустое значение в столбце '{column_name}', строка {row_number}."
        )

    try:
        value = float(raw_value.replace(",", "."))
    except ValueError as error:
        raise ValueError(
            f"Некорректное число в столбце '{column_name}', "
            f"строка {row_number}: {raw_value!r}."
        ) from error

    if not math.isfinite(value):
        raise ValueError(
            f"Неконечное значение в столбце '{column_name}', строка {row_number}."
        )

    return value


def is_empty_row(row: dict[str, str | None] | None) -> bool:
    """Return True when a CSV row is missing or contains only empty cells."""
    return not row or all(
        value is None or not value.strip()
        for value in row.values()
    )


def append_csv_row(
    columns: dict[str, list[float]],
    row: dict[str, str | None] | None,
    row_number: int,
) -> None:
    """Append one validated row to all corresponding data columns."""
    if is_empty_row(row):
        return

    for column_name in REQUIRED_COLUMNS:
        raw_value = row.get(column_name) if row is not None else None
        value = parse_numeric_cell(raw_value, column_name, row_number)
        columns[column_name].append(value)


def sort_columns_by_time(
    columns: dict[str, list[float]],
) -> dict[str, list[float]]:
    """Sort every data series by time while keeping rows aligned."""
    order = sorted(
        range(len(columns["time"])),
        key=columns["time"].__getitem__,
    )

    return {
        column_name: [values[index] for index in order]
        for column_name, values in columns.items()
    }


def load_csv(path: Path) -> dict[str, list[float]]:
    """Read and validate one simulation result CSV file."""
    columns = {
        column_name: []
        for column_name in REQUIRED_COLUMNS
    }

    with path.open("r", encoding="utf-8-sig", newline="") as csv_file:
        reader = csv.DictReader(csv_file)
        validate_csv_header(reader.fieldnames)

        for row_number, row in enumerate(reader, start=2):
            append_csv_row(columns, row, row_number)

    if not columns["time"]:
        raise ValueError("В CSV нет строк с данными.")

    return sort_columns_by_time(columns)


def safe_filename(value: str) -> str:
    """Convert a CSV stem to a safe filename component."""
    cleaned = re.sub(
        r"[^A-Za-zА-Яа-яЁё0-9._-]+",
        "_",
        value,
    ).strip("._-")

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

    output_axis.set_title(
        f"Результаты моделирования: {csv_path.stem}"
    )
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

    output_path = (
        IMAGE_DIR / f"actual_{safe_filename(csv_path.stem)}.png"
    )

    figure.savefig(output_path, dpi=160, bbox_inches="tight")
    plt.close(figure)

    return output_path


def parse_arguments() -> argparse.Namespace:
    """Parse command-line arguments."""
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


def process_csv_file(csv_path: Path) -> bool:
    """Build a plot for one CSV file; return whether it was successful."""
    try:
        data = load_csv(csv_path)
        image_path = create_plot(csv_path, data)

    except (OSError, ValueError) as error:
        print(
            f"Не удалось обработать {csv_path.name}: {error}",
            file=sys.stderr,
        )
        return False

    print(
        f"График создан: {image_path}\n"
        f"  Конечный выход: {data['temperature'][-1]:.6f}\n"
        f"  Конечная ошибка: {data['error'][-1]:.6f}"
    )

    return True


def find_csv_files(results_dir: Path) -> list[Path]:
    """Return sorted CSV files from the result directory."""
    if not results_dir.is_dir():
        print(f"Папка с результатами не найдена: {results_dir}")
        return []

    csv_files = sorted(results_dir.glob("*.csv"))

    if not csv_files:
        print(f"В папке {results_dir} пока нет CSV-файлов.")

    return csv_files


def main() -> int:
    """Generate plots for all valid CSV files in the result directory."""
    results_dir = parse_arguments().results_dir
    csv_files = find_csv_files(results_dir)

    if not csv_files:
        print("Сначала запустите C++-программу и выполните моделирование.")
        return 0

    generated_count = sum(
        process_csv_file(csv_path)
        for csv_path in csv_files
    )

    if generated_count == 0:
        print("Не удалось построить графики: нет подходящих CSV-файлов.")
        return 1

    print(
        f"\nГотово. Создано графиков: {generated_count}. "
        f"Папка: {IMAGE_DIR}"
    )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
