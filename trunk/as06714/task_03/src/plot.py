"""Графики переходных процессов ПР №3 (вариант 7) по CSV-файлам из doc/data.

Запуск из каталога task_03:
    py src/plot.py            - все графики отчёта в doc/images
    py src/plot.py --show     - то же и показать окно с графиком интерактивного запуска
"""
import os
import subprocess
import sys

try:
    import matplotlib
    import pandas as pd
except ImportError:
    print("Installing missing packages (matplotlib, pandas)...")
    subprocess.check_call([sys.executable, "-m", "pip", "install", "matplotlib", "pandas"])
    import matplotlib
    import pandas as pd

SHOW = "--show" in sys.argv
if not SHOW:
    matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "doc", "data")
IMAGES = os.path.join(ROOT, "doc", "images")

PLANTS = {
    "Linear_1_7": "Линейная модель 1.7",
    "Nonlinear_2_9": "Нелинейная модель 2.9",
    "DiffEquation_3_1_driven": "ДУ 3.1 с нагревателем",
}
COLOR_OPEN = "tab:green"
COLOR_Y = "tab:blue"
COLOR_U = "tab:red"

LABEL_TEMPERATURE = "температура y"
LEGEND_LOWER_RIGHT = "lower right"


def load(name):
    path = os.path.join(DATA, name)
    return pd.read_csv(path) if os.path.exists(path) else None


def load_index():
    path = os.path.join(DATA, "index.csv")
    if not os.path.exists(path):
        return {}
    frame = pd.read_csv(path)
    return {row.file: row for row in frame.itertuples()}


def gains_label(index, name):
    row = index.get(name)
    if row is None:
        return name
    return f"Kp={row.kp:.4g}, Ki={row.ki:.4g}, Kd={row.kd:.4g}"


def save(fig, name):
    os.makedirs(IMAGES, exist_ok=True)
    path = os.path.join(IMAGES, name)
    fig.savefig(path, dpi=130, bbox_inches="tight")
    plt.close(fig)
    print(f"[OK] {os.path.relpath(path, ROOT)}")


def style(ax, xlabel="t", ylabel="y"):
    ax.grid(True, linestyle=":", alpha=0.6)
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)


def plot_setpoints(plant, title):
    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(9, 7), sharex=True,
                                     gridspec_kw={"height_ratios": [3, 2]})
    colors = ["tab:blue", "tab:orange", "tab:purple"]
    for w, color in zip((10, 20, 30), colors):
        frame = load(f"{plant}_w{w}.csv")
        if frame is None:
            continue
        ax_y.plot(frame["t"], frame["y"], color=color, linewidth=2, label=f"y(t), w = {w}")
        ax_y.axhline(w, color=color, linestyle="--", linewidth=1)
        ax_u.step(frame["t"], frame["u"], where="post", color=color, label=f"u(t), w = {w}")
    ax_y.set_title(f"{title}: ПИД-регулятор, разные уставки температуры")
    style(ax_y, "", LABEL_TEMPERATURE)
    style(ax_u, "t", "управление u")
    ax_y.legend(loc=LEGEND_LOWER_RIGHT)
    ax_u.legend(loc="upper right")
    save(fig, f"{plant}_setpoints.png")


def plot_controllers(plant, title, index):
    open_loop = load(f"{plant}_open.csv")
    fig, axes = plt.subplots(1, 3, figsize=(15, 4.3), sharey=True)
    for ax, kind in zip(axes, ("P", "PI", "PID")):
        frame = load(f"{plant}_{kind}.csv")
        if frame is None:
            continue
        if open_loop is not None:
            ax.plot(open_loop["t"], open_loop["y"], color=COLOR_OPEN, linewidth=1.5,
                    label="объект без регулятора")
        ax.plot(frame["t"], frame["y"], color=COLOR_Y, linewidth=2, label="y(t)")
        ax.axhline(frame["w"].iloc[0], color="gray", linestyle="--", linewidth=1, label="w")
        ax_u = ax.twinx()
        ax_u.step(frame["t"], frame["u"], where="post", color=COLOR_U, linewidth=1.2, label="u(t)")
        ax_u.tick_params(axis="y", colors=COLOR_U)
        ax.set_title(f"{kind}: {gains_label(index, f'{plant}_{kind}.csv')}", fontsize=10)
        style(ax)
        lines = ax.get_legend_handles_labels()
        lines_u = ax_u.get_legend_handles_labels()
        ax.legend(lines[0] + lines_u[0], lines[1] + lines_u[1], fontsize=8, loc="center right")
    fig.suptitle(f"{title}: П-, ПИ- и ПИД-регулятор (w = 20); красная ось — u")
    save(fig, f"{plant}_controllers.png")


def plot_family(plant, title, files, suffix, heading, index):
    fig, ax = plt.subplots(figsize=(9, 5))
    setpoint = None
    for i, name in enumerate(files, start=1):
        frame = load(name)
        if frame is None:
            continue
        setpoint = frame["w"].iloc[0]
        ax.plot(frame["t"], frame["y"], linewidth=1.8, label=f"{i}) {gains_label(index, name)}")
    if setpoint is not None:
        ax.axhline(setpoint, color="gray", linestyle="--", linewidth=1)
        top = max(ax.get_ylim()[1], setpoint * 1.2)
        ax.set_ylim(min(ax.get_ylim()[0], 0), min(top, setpoint * 3))
    ax.set_title(f"{title}: {heading}")
    style(ax, "t", LABEL_TEMPERATURE)
    ax.legend(fontsize=8, loc="center right")
    save(fig, f"{plant}_{suffix}.png")


def plot_mode_b(plant, title):
    frame = load(f"{plant}_modeB.csv")
    if frame is None:
        return
    eps = 0.01
    w = frame["w"].iloc[0]
    fig, (ax, ax_zoom) = plt.subplots(1, 2, figsize=(13, 4.3))
    ax.plot(frame["t"], frame["y"], color=COLOR_Y, linewidth=2, marker="o", markersize=3, label="y(t)")
    ax.axhline(w, color="gray", linestyle="--", linewidth=1, label="w")
    style(ax, "t", LABEL_TEMPERATURE)
    ax.legend(loc=LEGEND_LOWER_RIGHT)
    ax.set_title("выход объекта")
    ax_zoom.plot(frame["t"], frame["e"].abs(), color=COLOR_U, marker="o", markersize=3, label="|e(t)|")
    ax_zoom.axhline(eps, color="black", linestyle="--", linewidth=1, label="ε = 0.01")
    ax_zoom.set_yscale("log")
    style(ax_zoom, "t", "|e|")
    ax_zoom.legend()
    ax_zoom.set_title(f"ошибка, остановка на такте {int(frame['k'].iloc[-1])}")
    fig.suptitle(f"{title}: режим Б (до |e| ≤ ε пять тактов подряд), w = {w:g}")
    save(fig, f"{plant}_modeB.png")


def plot_uncontrollable():
    """Model 3.1 без входа: выход с регулятором и без него совпадает."""
    pid = load("DiffEquation_3_1_PID.csv")
    free = load("DiffEquation_3_1_open.csv")
    if pid is None or free is None:
        return
    fig, (ax, ax_u) = plt.subplots(1, 2, figsize=(13, 4.3))
    ax.plot(free["t"], free["y"], color=COLOR_OPEN, linewidth=5, alpha=0.5, label="без регулятора")
    ax.plot(pid["t"], pid["y"], color=COLOR_Y, linewidth=1.8, linestyle="--", label="с ПИД-регулятором")
    ax.axhline(pid["w"].iloc[0], color="gray", linestyle="--", linewidth=1, label="уставка w = 20")
    ax.set_title("выход y(t): кривые совпадают")
    style(ax, "t, с", LABEL_TEMPERATURE)
    ax.legend()
    ax_u.step(pid["t"], pid["u"], where="post", color=COLOR_U, linewidth=1.5, label="u(t)")
    ax_u.set_title("управление: интеграл выводит нагреватель на предел 100")
    style(ax_u, "t, с", "управление u")
    ax_u.legend()
    fig.suptitle("ДУ 3.1 dy/dt = −a·y: вход не входит в уравнение, объект неуправляем (y0 = 30)")
    save(fig, "DiffEquation_3_1_uncontrollable.png")


def plot_interactive():
    frame = load("interactive.csv")
    if frame is None:
        return
    fig, ax = plt.subplots(figsize=(9, 5))
    ax.plot(frame["t"], frame["y"], color=COLOR_Y, linewidth=2, label="y(t)")
    ax.plot(frame["t"], frame["w"], color="gray", linestyle="--", label="w")
    ax_u = ax.twinx()
    ax_u.step(frame["t"], frame["u"], where="post", color=COLOR_U, label="u(t)")
    ax_u.set_ylabel("u", color=COLOR_U)
    style(ax)
    ax.set_title("Последний интерактивный запуск")
    lines = ax.get_legend_handles_labels()
    lines_u = ax_u.get_legend_handles_labels()
    ax.legend(lines[0] + lines_u[0], lines[1] + lines_u[1], loc=LEGEND_LOWER_RIGHT)
    if SHOW:
        plt.show()
    save(fig, "interactive.png")


def main():
    if not os.path.isdir(DATA):
        print("[ERROR] doc/data not found. Run the program first (as06714_task_03 --report).")
        return 1
    index = load_index()
    for plant, title in PLANTS.items():
        if load(f"{plant}_PID.csv") is None:
            continue
        plot_setpoints(plant, title)
        plot_controllers(plant, title, index)
        plot_family(plant, title, [f"{plant}_zn_{k}.csv" for k in ("P", "PI", "PID")],
                    "zn", "настройка по Зиглеру–Никольсу (w = 20)", index)
        plot_family(plant, title, [f"{plant}_tune{i}.csv" for i in range(1, 7)],
                    "tuning", "шаги последовательного подбора (w = 20)", index)
        plot_mode_b(plant, title)
    plot_uncontrollable()
    plot_interactive()
    return 0


if __name__ == "__main__":
    sys.exit(main())
