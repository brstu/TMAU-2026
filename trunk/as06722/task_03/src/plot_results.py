import csv
import os
import subprocess
import sys
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent.parent


def open_image(path):
    try:
        if os.name == "nt":
            os.startfile(str(path))
        elif sys.platform == "darwin":
            subprocess.Popen(["open", str(path)])
        else:
            subprocess.Popen(["xdg-open", str(path)])
    except Exception as error:
        print("Не удалось автоматически открыть график:", error)


def read_csv(path):
    steps, times, targets, outputs, errors, commands = [], [], [], [], [], []
    with open(path, "r", newline="", encoding="utf-8-sig") as file:
        reader = csv.DictReader(file)
        required = {"step", "time", "target", "output", "error", "command"}
        if not reader.fieldnames or not required.issubset(reader.fieldnames):
            raise ValueError("Неверный формат CSV: " + str(path))
        for row in reader:
            steps.append(int(row["step"]))
            times.append(float(row["time"]))
            targets.append(float(row["target"]))
            outputs.append(float(row["output"]))
            errors.append(float(row["error"]))
            commands.append(float(row["command"]))
    return {
        "step": steps,
        "time": times,
        "target": targets,
        "output": outputs,
        "error": errors,
        "command": commands,
    }


def plot_process(data, title, image_path, stop_marker=False, open_after=True):
    figure, (upper, lower) = plt.subplots(2, 1, figsize=(10, 7), sharex=True,
                                          gridspec_kw={"height_ratios": [2, 1]})
    upper.plot(data["step"], data["target"], "--", linewidth=1.8, label="Уставка")
    upper.plot(data["step"], data["output"], linewidth=2.0, label="Выход объекта")
    upper.set_ylabel("Температура / выход")
    upper.set_title(title)
    upper.grid(True, alpha=0.35)
    upper.legend(loc="best")

    lower.plot(data["step"], data["command"], color="tab:orange", linewidth=1.6,
               label="Управляющее воздействие")
    lower.plot(data["step"], data["error"], color="tab:red", alpha=0.7,
               linewidth=1.2, label="Ошибка")
    lower.set_xlabel("Номер шага")
    lower.set_ylabel("u и e")
    lower.grid(True, alpha=0.35)
    lower.legend(loc="best")

    if stop_marker and data["step"]:
        upper.axvline(data["step"][-1], color="0.35", linestyle=":", linewidth=1.5)
        lower.axvline(data["step"][-1], color="0.35", linestyle=":", linewidth=1.5)
        upper.annotate("останов по допуску",
                       xy=(data["step"][-1], data["output"][-1]),
                       xytext=(-120, 20), textcoords="offset points",
                       arrowprops={"arrowstyle": "->", "color": "0.35"})

    figure.tight_layout()
    figure.savefig(image_path, dpi=160)
    plt.close(figure)
    print("Сохранён график:", image_path)
    if open_after:
        open_image(image_path)


def plot_tuning(folder, image_path):
    names = [("tuning_p.csv", "P-регулятор"),
             ("tuning_pi.csv", "PI-регулятор"),
             ("tuning_pid.csv", "PID-регулятор")]
    figure, (upper, lower) = plt.subplots(2, 1, figsize=(10, 7), sharex=True,
                                          gridspec_kw={"height_ratios": [2, 1]})
    reference = None
    for filename, label in names:
        path = Path(folder) / filename
        if not path.exists():
            continue
        data = read_csv(path)
        if reference is None:
            reference = data
        upper.plot(data["step"], data["output"], linewidth=1.8, label=label)
        lower.plot(data["step"], data["command"], linewidth=1.4, label=label)

    if reference is not None:
        upper.plot(reference["step"], reference["target"], "k--", linewidth=1.4,
                   label="Уставка")
    upper.set_title("Подбор коэффициентов ПИД-регулятора (Model 3.2)")
    upper.set_ylabel("Выход объекта")
    upper.grid(True, alpha=0.35)
    upper.legend(loc="best")
    lower.set_xlabel("Номер шага")
    lower.set_ylabel("Управляющее воздействие")
    lower.grid(True, alpha=0.35)
    lower.legend(loc="best")
    figure.tight_layout()
    figure.savefig(image_path, dpi=160)
    plt.close(figure)
    print("Сохранён график:", image_path)


def examples():
    data_folder = ROOT / "doc" / "data"
    figure_folder = ROOT / "doc" / "figures"
    figure_folder.mkdir(parents=True, exist_ok=True)

    titles = {
        "linear_sp05": ("Model 1.4", 0.5),
        "nonlinear_sp03": ("Model 2.8", 0.3),
        "nonlinear_sp05": ("Model 2.8", 0.5),
        "diff_sp1": ("Model 3.2", 1.0),
        "diff_sp2": ("Model 3.2", 2.0),
        "diff_modeb": ("Model 3.2, режим Б", 2.0),
    }

    for name, (plant, setpoint) in titles.items():
        path = data_folder / (name + ".csv")
        if not path.exists():
            print("Пропущен (нет файла):", path)
            continue
        plot_process(read_csv(path),
                     plant + ", уставка " + str(setpoint),
                     figure_folder / (name + ".png"),
                     stop_marker=(name == "diff_modeb"),
                     open_after=False)

    tuning_path = figure_folder / "tuning.png"
    plot_tuning(data_folder, tuning_path)
    if tuning_path.exists():
        open_image(tuning_path)
    return 0


def single(path):
    candidate = Path(path)
    if not candidate.is_absolute() and not candidate.exists():
        candidate = ROOT / path
    if not candidate.exists():
        print("Файл не найден:", candidate)
        print("Для ПР3 сначала запустите C++ программу: run_lab3.py или task03.exe --examples")
        return 1
    data = read_csv(candidate)
    title = "Переходный процесс, уставка " + str(data["target"][0] if data["target"] else 0)
    output = candidate.with_suffix(".png")
    if candidate.name == "results.csv":
        output = ROOT / "results.png"
    plot_process(data, title, output)
    return 0


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "--examples":
        return examples()
    if len(sys.argv) > 1:
        return single(sys.argv[1])
    return single("results.csv")


if __name__ == "__main__":
    sys.exit(main())
