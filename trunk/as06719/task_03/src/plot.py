import csv
from pathlib import Path

import matplotlib.pyplot as plt


# -------------------------------------------------
# Пути к файлам
# -------------------------------------------------

BASE_DIR = Path(__file__).resolve().parent.parent
CSV_FILE = BASE_DIR / "results.csv"
IMAGES_DIR = BASE_DIR / "doc" / "images"

IMAGES_DIR.mkdir(parents=True, exist_ok=True)


# -------------------------------------------------
# Чтение CSV
# -------------------------------------------------

def read_data():
    if not CSV_FILE.exists():
        raise FileNotFoundError(
            f"Файл results.csv не найден: {CSV_FILE}"
        )

    with open(
        CSV_FILE,
        "r",
        encoding="utf-8-sig",
        newline=""
    ) as file:
        reader = csv.DictReader(file, delimiter=";")
        rows = list(reader)

    if not rows:
        raise ValueError("Файл results.csv пуст.")

    required_columns = [
        "Time",
        "Setpoint",
        "Output",
        "OpenLoopOutput",
        "Error",
        "Control",
        "Model",
        "Mode",
    ]

    for column in required_columns:
        if column not in rows[0]:
            raise ValueError(
                f"В CSV отсутствует столбец: {column}"
            )

    return rows


# -------------------------------------------------
# Построение графиков
# -------------------------------------------------

def main():
    rows = read_data()

    time = [float(row["Time"]) for row in rows]
    setpoint = [float(row["Setpoint"]) for row in rows]
    output = [float(row["Output"]) for row in rows]

    open_loop = [
        float(row["OpenLoopOutput"]) for row in rows
    ]

    error = [float(row["Error"]) for row in rows]
    control = [float(row["Control"]) for row in rows]

    model = rows[0]["Model"].strip()
    mode = rows[0]["Mode"].strip()

    if mode not in ("1", "2"):
        raise ValueError(
            f"Неизвестный режим моделирования: {mode}"
        )

    setpoint_value = setpoint[0]

    filename_prefix = (
        f"{model}_setpoint_{setpoint_value:g}_mode_{mode}"
    )

    # Общий стиль
    plt.rcParams.update({
        "font.family": "DejaVu Sans",
        "font.size": 11,
        "axes.titlesize": 14,
        "axes.labelsize": 12,
        "legend.fontsize": 10,
        "axes.grid": True,
        "grid.alpha": 0.3,
    })

    # =================================================
    # ГРАФИК 1. ПЕРЕХОДНЫЙ ПРОЦЕСС
    # =================================================

    fig1, ax1 = plt.subplots(figsize=(11, 6))

    ax1.plot(
        time,
        open_loop,
        color="green",
        linewidth=2,
        label="Объект без регулятора"
    )

    ax1.plot(
        time,
        output,
        color="blue",
        linewidth=2,
        label="Выход объекта с ПИД-регулятором"
    )

    ax1.plot(
        time,
        control,
        color="red",
        linewidth=2,
        label="Управляющее воздействие"
    )

    ax1.axhline(
        y=setpoint_value,
        color="black",
        linestyle="--",
        linewidth=1.5,
        label="Заданное значение"
    )

    ax1.set_title(
        f"Переходный процесс системы управления\n"
        f"{model}, режим {mode}"
    )

    ax1.set_xlabel("Время")
    ax1.set_ylabel("Значение, усл. ед.")

    ax1.grid(True, alpha=0.3)
    ax1.legend(loc="best")
    ax1.margins(x=0.02, y=0.1)

    fig1.tight_layout()

    transition_path = (
        IMAGES_DIR /
        f"{filename_prefix}_transition.png"
    )

    fig1.savefig(
        transition_path,
        dpi=300,
        bbox_inches="tight"
    )

    # =================================================
    # ГРАФИК 2. ОШИБКА РЕГУЛИРОВАНИЯ
    # =================================================

    fig2, ax2 = plt.subplots(figsize=(11, 6))

    ax2.plot(
        time,
        error,
        color="purple",
        linewidth=2,
        label="Ошибка регулирования"
    )

    ax2.axhline(
        y=0,
        color="black",
        linestyle="--",
        linewidth=1.5,
        label="Нулевая ошибка"
    )

    ax2.set_title(
        f"Изменение ошибки регулирования\n"
        f"{model}, режим {mode}"
    )

    ax2.set_xlabel("Время")
    ax2.set_ylabel("Отклонение, усл. ед.")

    ax2.grid(True, alpha=0.3)
    ax2.legend(loc="best")
    ax2.margins(x=0.02, y=0.1)

    fig2.tight_layout()

    error_path = (
        IMAGES_DIR /
        f"{filename_prefix}_error.png"
    )

    fig2.savefig(
        error_path,
        dpi=300,
        bbox_inches="tight"
    )

    # =================================================
    # РЕЗУЛЬТАТ
    # =================================================

    print("Графики успешно построены!")
    print(f"Модель: {model}")
    print(f"Режим моделирования: {mode}")
    print(f"Переходный процесс: {transition_path}")
    print(f"Ошибка регулирования: {error_path}")

    # Показать оба графика в обычных окнах Matplotlib
    plt.show()


# -------------------------------------------------
# Запуск программы
# -------------------------------------------------

if __name__ == "__main__":
    try:
        main()
    except Exception as exception:
        print(f"Ошибка: {exception}")
        raise