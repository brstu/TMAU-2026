"""Run C++ experiments and display the five report figures in one window."""
import argparse
import csv
import math
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
MODELS = {
    1: ("1.10", "Линейная модель с задержкой", (0.50, 0.12, 0.02)),
    2: ("2.4", "Нелинейная логарифмическая модель", (0.40, 0.80, 0.02)),
    3: ("3.8", "Затухание с квадратичным членом", (1.20, 0.70, 0.04)),
}
TARGETS = (20.5, 21.0)
PLOT_TOLERANCE = 0.02
TOLERANCES = (0.05, PLOT_TOLERANCE, 0.005)
COLORS = ("#007e87", "#69449e", "#c06a20")
STEPS = 200

def experiment(model, mode, target, epsilon, gains, name):
    file = BUILD / "examples" / f"{name}.csv"
    args = (model, mode, target, STEPS, epsilon, *gains)
    with TemporaryDirectory(dir=file.parent) as working_directory:
        run = subprocess.run([str(BUILD / "pid20.exe"), *map(str, args)], check=True,
                             cwd=working_directory, capture_output=True, text=True, encoding="utf-8")
        (Path(working_directory) / "results.csv").replace(file)
    with file.open(newline="", encoding="utf-8") as handle:
        rows = [{key: float(value) for key, value in row.items()} for row in csv.DictReader(handle)]
    return rows, run.stdout.split()[0]

def measure(rows, tolerance):
    outside = [i for i, row in enumerate(rows) if abs(row["error"]) > tolerance]
    settled = outside[-1] + 1 if outside else 0
    return (abs(rows[-1]["error"]),
            max(row["temperature"] - row["target"] for row in rows),
            settled if settled < len(rows) else None)

def panel(ax, rows, key, label, color, until=None, end_marker=False):
    plot = [r for r in rows if until is None or r["time"] <= until]
    ax.plot([r["time"] for r in plot], [r[key] for r in plot], label=label, color=color)
    if end_marker:
        ax.scatter(plot[-1]["time"], plot[-1][key], color=color, s=22, zorder=4)

def target_line(ax, target, color):
    ax.axhline(target, color=color, linewidth=1.1, linestyle=(0, (4, 4)), alpha=0.55)

def model_page(model):
    code, title, gains = MODELS[model]
    fig, axes = new_page(f"{code}   {title}", "Режим А · отсчёты объекта и команда актуатора")
    observations = []
    for index, target in enumerate(TARGETS):
        rows, _ = experiment(model, "A", target, 0.02, gains, f"model{model}_{index}")
        end = 8.0 if model == 3 else 40.0
        label = f"{target:g} °C"
        panel(axes[0], rows, "temperature", label, COLORS[index], end)
        target_line(axes[0], target, COLORS[index])
        panel(axes[1], rows, "input", label, COLORS[index], end)
        observations.append((code, target, *measure(rows, 0.02)))
    style_axes(axes, ("Температура, °C", "Команда нагревателя"))
    return fig, observations

def tuning_page():
    fig, axes = new_page("Последовательная настройка ПИД", "Модель 1.10 · уставка 21,0 °C")
    gains = MODELS[1][2]
    stages = ((gains[0], 0, 0), (gains[0], gains[1], 0), gains)
    observations = []
    for index, (label, trial) in enumerate(zip(("П", "ПИ", "ПИД"), stages)):
        rows, _ = experiment(1, "A", 21, 0.02, trial, f"tuning_{index}")
        panel(axes[0], rows, "temperature", label, COLORS[index], 24)
        panel(axes[1], rows, "input", label, COLORS[index], 24)
        observations.append((label, *trial, *measure(rows, 0.02)))
    target_line(axes[0], 21, "#445769")
    style_axes(axes, ("Температура, °C", "Команда нагревателя"))
    return fig, observations

def tolerance_page():
    fig, axes = new_page("Остановка по допуску", "Режим Б · предел 200 шагов · точки отмечают момент остановки")
    observations = []
    for index, target in enumerate(TARGETS):
        for model, (code, _, gains) in MODELS.items():
            for eps in TOLERANCES:
                rows, stop = experiment(model, "B", target, eps, gains,
                                        f"modeb_{model}_{index}_{eps}")
                final = rows[-1]
                observations.append((code, target, eps, int(final["k"]), final["time"],
                                     abs(final["error"]), stop))
                if math.isclose(eps, PLOT_TOLERANCE, rel_tol=0.0, abs_tol=1e-12):
                    panel(axes[index], rows, "error", code, COLORS[model-1], end_marker=True)
        for boundary in (-PLOT_TOLERANCE, PLOT_TOLERANCE):
            target_line(axes[index], boundary, "#445769")
    style_axes(axes, ("Ошибка при 20,5 °C", "Ошибка при 21,0 °C"))
    return fig, observations

def style_axes(axes, labels):
    for axis, title in zip(axes, labels):
        axis.set_title(title, loc="left")
        axis.set_xlabel("Время, с")
        axis.grid(True, color="#e1e8ef")
        axis.set_axisbelow(True)
        axis.legend(frameon=False, loc="best")

def new_page(title, subtitle):
    import matplotlib.pyplot as plt
    fig, axes = plt.subplots(1, 2, figsize=(11.6, 4.9))
    fig.suptitle(title, x=0.075, ha="left", y=0.96, fontweight="bold", fontsize=19)
    fig.text(0.075, 0.865, subtitle, color="#4d667a", fontsize=10)
    fig.subplots_adjust(left=0.075, right=0.96, top=0.76, bottom=0.17, wspace=0.24)
    return fig, axes

def write_table(name, columns, rows):
    with (BUILD / "examples" / name).open("w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(columns)
        writer.writerows(rows)

def gallery(paths):
    import tkinter as tk
    from PIL import Image, ImageTk
    root = tk.Tk()
    root.title("ТиМАУ · ЛР №3 · Масюк · Вариант 20")
    root.geometry(f"{min(1200, root.winfo_screenwidth()-80)}x{min(630, root.winfo_screenheight()-110)}")
    root.configure(bg="#f5f8fb")
    canvas = tk.Label(root, bg="#f5f8fb")
    controls = tk.Frame(root, bg="#f5f8fb", pady=6)
    controls.pack(side="bottom")
    canvas.pack(fill="both", expand=True)
    tag = tk.Label(controls, width=24, bg="#f5f8fb", font=("Segoe UI", 10, "bold"))
    index = 0
    pictures = [Image.open(path).convert("RGB") for path in paths]
    labels = ("Модель 1.10", "Модель 2.4", "Модель 3.8", "Настройка ПИД", "Режим Б")

    def draw(_event=None):
        image = pictures[index].copy()
        image.thumbnail((max(canvas.winfo_width()-12, 1), max(canvas.winfo_height()-12, 1)),
                        Image.Resampling.LANCZOS)
        canvas.picture = ImageTk.PhotoImage(image)
        canvas.config(image=canvas.picture)
        tag.config(text=f"{index+1} / {len(paths)}  {labels[index]}")

    def move(step):
        nonlocal index
        index = (index + step) % len(paths)
        draw()

    tk.Button(controls, text="←", width=6, command=lambda: move(-1)).pack(side="left")
    tag.pack(side="left")
    tk.Button(controls, text="→", width=6, command=lambda: move(1)).pack(side="left")
    root.bind("<Left>", lambda _: move(-1))
    root.bind("<Right>", lambda _: move(1))
    canvas.bind("<Configure>", draw)
    root.update_idletasks()
    draw()
    root.mainloop()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Calculate and save without opening a window")
    parser.add_argument("--report", action="store_true", help="Refresh PNG files inside the report")
    args = parser.parse_args()
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    plt.rcParams.update({"figure.facecolor": "#f5f8fb", "savefig.facecolor": "#f5f8fb",
                         "axes.spines.top": False, "axes.spines.right": False,
                         "text.color": "#1a3148", "font.family": "DejaVu Sans"})
    (BUILD / "examples").mkdir(parents=True, exist_ok=True)
    destination = ROOT / "doc" / "figures" if args.report else BUILD / "figures"
    destination.mkdir(parents=True, exist_ok=True)
    paths = []
    model_rows = []
    for model in MODELS:
        fig, observations = model_page(model)
        paths.append(destination / f"model{model}.png")
        fig.savefig(paths[-1], dpi=150)
        plt.close(fig)
        model_rows.extend(observations)
    for name, factory, columns in (
        ("tuning", tuning_page, ("stage", "kp", "ki", "kd", "final_error", "peak_above_target", "settled_step")),
        ("modeb", tolerance_page, ("model", "target", "eps", "step", "time", "error", "reason")),
    ):
        fig, rows = factory()
        paths.append(destination / f"{name}.png")
        fig.savefig(paths[-1], dpi=150)
        plt.close(fig)
        write_table(f"{name}_summary.csv", columns, rows)
    write_table("modea_summary.csv", ("model", "target", "final_error", "peak_above_target",
                                      "settled_step"), model_rows)
    print(f"CSV: {BUILD / 'examples'}")
    print(f"PNG: {destination}")
    if not args.check:
        gallery(paths)

if __name__ == "__main__":
    main()
