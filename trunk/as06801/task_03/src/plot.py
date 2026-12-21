"""Графики переходных процессов для практической работы №3.

Режимы запуска:
    python plot.py файл.csv [файл.csv ...] [--show]
    python plot.py --examples DIR [--show]

Первый режим строит отдельный график для каждого CSV-файла (PNG рядом с файлом,
в подкаталоге plots). Второй режим читает набор экспериментов, сохранённых
программой pid_task_03 --examples, и собирает сводные рисунки для отчёта:
настройку П/ПИ/ПИД, графики для разных уставок и остановку в режиме Б.
"""
import argparse
import csv
import sys
from pathlib import Path

import matplotlib

if "--show" not in sys.argv:
    matplotlib.use("Agg")
import matplotlib.pyplot as pyplot  # noqa: E402

COLORS = {
    "output": "#1f77b4",
    "setpoint": "#d62728",
    "control": "#2ca02c",
    "error": "#ff7f0e",
}


def read_csv(path):
    """Читает CSV программы (step,time,setpoint,output,error,control)."""
    steps, times, setpoints, outputs, errors, controls = [], [], [], [], [], []
    with Path(path).open(newline="", encoding="utf-8-sig") as handle:
        for row in csv.DictReader(handle):
            steps.append(int(float(row["step"])))
            times.append(float(row["time"]))
            setpoints.append(float(row["setpoint"]))
            outputs.append(float(row["output"]))
            errors.append(float(row["error"]))
            controls.append(float(row["control"]))
    return {
        "step": steps,
        "time": times,
        "setpoint": setpoints,
        "output": outputs,
        "error": errors,
        "control": controls,
    }


def draw_trace(axes, data, title):
    """Рисует y(t) и w(t) на левой оси, u(t) — на правой."""
    steps = data["step"]
    axes.plot(steps, data["output"], color=COLORS["output"], linewidth=1.8, label="y(τ)")
    axes.plot(steps, data["setpoint"], color=COLORS["setpoint"], linestyle="--",
              linewidth=1.4, label="w(τ)")
    axes.set_xlabel("Номер шага τ")
    axes.set_ylabel("Температура / выход y")
    axes.grid(alpha=0.3)
    axes.set_title(title, fontsize=11)

    twin = axes.twinx()
    twin.plot(steps, data["control"], color=COLORS["control"], linewidth=1.2, alpha=0.8,
              label="u(τ)")
    twin.set_ylabel("Управление u")
    twin.set_ylim(bottom=min(0.0, min(data["control"]) - 5.0),
                  top=max(1.0, max(data["control"]) + 5.0))

    handles = axes.get_lines() + twin.get_lines()
    axes.legend(handles, [h.get_label() for h in handles], loc="best", fontsize=8)
    return twin


def plot_single(path, show):
    """Строит отдельный рисунок для одного CSV-файла."""
    data = read_csv(path)
    figure, axes = pyplot.subplots(figsize=(8.5, 4.5))
    draw_trace(axes, data, Path(path).stem)
    figure.tight_layout()

    folder = Path(path).parent / "plots"
    folder.mkdir(exist_ok=True)
    image = folder / f"{Path(path).stem}.png"
    figure.savefig(image, dpi=130)
    print(f"График сохранён: {image}")
    if not show:
        pyplot.close(figure)


def load_examples(folder):
    """Читает все CSV из каталога экспериментов."""
    result = {}
    for path in sorted(Path(folder).glob("*.csv")):
        result[path.stem] = read_csv(path)
    return result


def save_grid(image, figure, show):
    """Сохраняет общий рисунок сетки графиков и закрывает его."""
    figure.tight_layout(rect=(0, 0, 1, 0.94))
    figure.savefig(image, dpi=130)
    print(f"График сохранён: {image}")
    if not show:
        pyplot.close(figure)


def plot_tuning(data, out, show):
    """Сетка П -> ПИ -> ПИД для моделей 1.3 и 3.1."""
    for plant, prefix in (("1_3", "Model 1.3"), ("3_1", "Model 3.1")):
        keys = [f"tuning_{plant}_P", f"tuning_{plant}_PI", f"tuning_{plant}_PID"]
        if not all(k in data for k in keys):
            continue
        figure, axes = pyplot.subplots(1, 3, figsize=(16, 4.2))
        for ax, key in zip(axes, keys):
            draw_trace(ax, data[key], key.split("_")[-1])
        figure.suptitle(f"Настройка регулятора — {prefix}")
        save_grid(out / f"tuning_{plant}.png", figure, show)


def plot_setpoints(data, out, show):
    """Сетка переходных процессов для разных заданных значений."""
    groups = [
        ("setpoints_1_3", "Model 1.3", ["setpoint_1_3_w40", "setpoint_1_3_w60"]),
        ("setpoints_2_7", "Model 2.7", ["setpoint_2_7_w25", "setpoint_2_7_w20"]),
        ("setpoints_3_1", "Model 3.1", ["setpoint_3_1_w40", "setpoint_3_1_w60"]),
    ]
    for name, title, keys in groups:
        if not all(k in data for k in keys):
            continue
        figure, axes = pyplot.subplots(1, len(keys), figsize=(7 * len(keys), 4.2))
        for ax, key in zip(axes, keys):
            draw_trace(ax, data[key], key.replace("setpoint_", "").replace("_", " "))
        figure.suptitle(f"Переходные процессы — {title}")
        save_grid(out / f"{name}.png", figure, show)


def plot_modeb(data, out, show):
    """Сетка режима Б с точкой остановки при достижении допуска."""
    keys = [k for k in ("modeB_1_3", "modeB_2_7", "modeB_3_1") if k in data]
    if not keys:
        return
    figure, axes = pyplot.subplots(1, len(keys), figsize=(6.5 * len(keys), 4.2))
    for ax, key in zip(axes, keys):
        draw_trace(ax, data[key], key)
        last_step = data[key]["step"][-1]
        last_output = data[key]["output"][-1]
        ax.plot([last_step], [last_output], "o", color="black", markersize=6,
                label="остановка")
        ax.legend(fontsize=8)
    figure.suptitle("Режим Б: остановка при достижении допуска")
    save_grid(out / "modeb.png", figure, show)


def plot_examples(folder, out_dir, show):
    """Собирает сводные графики для отчёта по экспериментам."""
    folder = Path(folder)
    out = Path(out_dir) if out_dir else folder / "plots"
    out.mkdir(parents=True, exist_ok=True)
    data = load_examples(folder)
    if not data:
        print(f"В каталоге {folder} нет CSV-файлов экспериментов.")
        return

    plot_tuning(data, out, show)
    plot_setpoints(data, out, show)
    plot_modeb(data, out, show)
    if show:
        pyplot.show()


def main():
    parser = argparse.ArgumentParser(description="Графики переходных процессов ПИД-регулятора")
    parser.add_argument("paths", nargs="*", type=Path, help="csv-файлы с результатами")
    parser.add_argument("--show", action="store_true", help="показать графики в окнах")
    parser.add_argument("--examples", type=Path, help="каталог с CSV экспериментов --examples")
    parser.add_argument("--out", type=Path, help="каталог для PNG в режиме --examples")
    args = parser.parse_args()

    if args.examples is not None:
        plot_examples(args.examples, args.out, args.show)
        return

    if not args.paths:
        parser.error("нужно указать CSV-файлы или использовать --examples DIR")
    missing = [str(path) for path in args.paths if not path.is_file()]
    if missing:
        sys.exit("Файлы не найдены: " + ", ".join(missing))

    if args.show and len(args.paths) > 6:
        args.show = False
    for path in args.paths:
        plot_single(path, args.show)
    if args.show:
        pyplot.show()


if __name__ == "__main__":
    main()
