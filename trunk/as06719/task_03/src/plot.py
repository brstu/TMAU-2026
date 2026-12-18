"""Построение графиков переходных процессов для отчёта (ЛР №3).

Скрипт запускает C++ программу PidControl с нужными ключами, сохраняет
CSV-таблицы в doc/results и графики в doc/images.

    py src/plot.py                      # все эксперименты отчёта, графики только в файлы
    py src/plot.py --show               # + показать окна с графиками
    py src/plot.py --exe build/PidControl.exe --root .
    py src/plot.py --csv a.csv b.csv --out my.png   # произвольный график по CSV
    py src/plot.py --csv run.csv --show             # только показать окно, файл не создаётся

Синий — выходная переменная y(t), красный — управляющее воздействие u(t),
чёрный пунктир — заданное значение w.
"""
import argparse
import csv
import os
import re
import subprocess
import sys

import matplotlib

# Окна нужны только при --show; иначе работаем без GUI
if "--show" not in sys.argv:
    matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

STEP_AXIS = "шаг k"
TIME_AXIS = "время t, с"

PLANTS = {
    1: ("Linear_1_9", "Линейная модель 1.9", 40, STEP_AXIS),
    2: ("Nonlinear_2_3", "Нелинейная модель 2.3", 40, STEP_AXIS),
    3: ("DiffEquation_3_7", "Дифференциальное уравнение 3.7", 60, TIME_AXIS),
}
SETPOINTS = (20, 40, 60)
STAGES = {  # ступени последовательного подбора (Kp, Ki, Kd, подпись)
    1: [(1.5, 0, 0, "П: Kp=1.5"), (1.5, 0.2, 0, "ПИ: Kp=1.5, Ki=0.2"),
        (1.5, 0.2, 0.5, "ПИД: Kp=1.5, Ki=0.2, Kd=0.5")],
    2: [(1, 0, 0, "П: Kp=1"), (1, 0.5, 0, "ПИ: Kp=1, Ki=0.5"),
        (1, 0.5, 0.5, "ПИД: Kp=1, Ki=0.5, Kd=0.5")],
    3: [(2, 0, 0, "П: Kp=2"), (2, 2, 0, "ПИ: Kp=2, Ki=2"), (5, 5, 0, "ПИ: Kp=5, Ki=5"),
        (5, 5, 0.1, "ПИД: Kp=5, Ki=5, Kd=0.1")],
}


def find_exe(explicit):
    names = ["PidControl.exe", "PidControl"]
    candidates = [explicit] if explicit else [os.path.join("build", n) for n in names]
    for path in candidates:
        if path and os.path.isfile(path):
            return path
    sys.exit("[ERROR] PidControl executable not found. Build the project first or pass --exe.")


def run_sim(exe, args, csv_path):
    """Запустить программу, вернуть (строки CSV, словарь показателей качества)."""
    csv_path = os.path.abspath(csv_path)
    cmd = [os.path.abspath(exe), *map(str, args), "--quiet", "--no-plot",
           "--csv", os.path.basename(csv_path)]
    out = subprocess.run(cmd, cwd=os.path.dirname(csv_path),
                         capture_output=True, text=True, check=True).stdout

    def grab(label):
        m = re.search(label + r"\s*:\s*([^\n]+)", out)
        return m.group(1).strip() if m else "?"

    metrics = {"overshoot": grab(r"Overshoot, %"), "settling": grab(r"Settling step"),
               "final_error": grab(r"Final \|error\|"), "steps": grab(r"Steps simulated")}
    with open(csv_path, newline="") as f:
        rows = [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]
    return rows, metrics


def axes_pair(title, xlabel):
    fig, (ax_y, ax_u) = plt.subplots(2, 1, figsize=(9, 6.5), sharex=True,
                                     gridspec_kw={"height_ratios": [2, 1]})
    ax_y.set_title(title, fontweight="bold")
    ax_y.set_ylabel("y(t) — температура")
    ax_u.set_ylabel("u(t) — управление")
    ax_u.set_xlabel(xlabel)
    for ax in (ax_y, ax_u):
        ax.grid(True, linestyle=":", alpha=0.6)
    return fig, ax_y, ax_u


def finish(fig, ax_y, path, show):
    ax_y.legend(loc="best", fontsize=9)
    fig.tight_layout()
    if path:
        fig.savefig(path, dpi=130, bbox_inches="tight")
        print(f"[OK] {path}")
    if show:
        plt.show()
    plt.close(fig)


def xs(rows, use_time):
    return [r["t"] if use_time else r["step"] for r in rows]


def plot_setpoints(exe, plant, dirs, show):
    label, title, n, xlabel = PLANTS[plant]
    use_time = plant == 3
    fig, ax_y, ax_u = axes_pair(f"{title}: переходные процессы при разных заданиях", xlabel)
    for w, shade in zip(SETPOINTS, ("tab:green", "tab:blue", "tab:purple")):
        rows, _ = run_sim(exe, ["--plant", plant, "--mode", "A", "--steps", n, "--setpoint", w],
                          os.path.join(dirs["results"], f"{label}_w{w}.csv"))
        x = xs(rows, use_time)
        ax_y.plot(x, [r["y"] for r in rows], color=shade, linewidth=2, label=f"y(t), w = {w}")
        ax_y.axhline(w, color="black", linestyle="--", linewidth=0.8)
        ax_u.plot(x, [r["u"] for r in rows], color=shade, linestyle="-", linewidth=1.5,
                  label=f"u(t), w = {w}")
    ax_u.legend(loc="best", fontsize=8)
    finish(fig, ax_y, os.path.join(dirs["images"], f"{label}_setpoints.png"), show)


def plot_tuning(exe, plant, dirs, show):
    label, title, n, xlabel = PLANTS[plant]
    use_time = plant == 3
    fig, ax_y, ax_u = axes_pair(f"{title}: ступени подбора коэффициентов (w = 40)", xlabel)
    print("\n| Объект | Ступень | Перерегулирование, % | Время переходного процесса | Конечная ошибка |")
    for kp, ki, kd, caption in STAGES[plant]:
        csv_path = os.path.join(dirs["results"], f"{label}_tuning_{kp}_{ki}_{kd}.csv")
        rows, m = run_sim(exe, ["--plant", plant, "--mode", "A", "--steps", n * 5 if plant != 3 else 300,
                                "--setpoint", 40, "--kp", kp, "--ki", ki, "--kd", kd], csv_path)
        x = xs(rows, use_time)
        shown = [i for i, r in enumerate(rows) if r["step"] < n * (10 if plant == 3 else 1)]
        ax_y.plot([x[i] for i in shown], [rows[i]["y"] for i in shown], linewidth=2, label=caption)
        ax_u.plot([x[i] for i in shown], [rows[i]["u"] for i in shown], linewidth=1.5)
        print(f"| {label} | {caption} | {m['overshoot']} | {m['settling']} | {m['final_error']} |")
    ax_y.axhline(40, color="black", linestyle="--", linewidth=0.8, label="w = 40")
    finish(fig, ax_y, os.path.join(dirs["images"], f"{label}_tuning.png"), show)


def plot_mode_b(exe, dirs, show, eps=0.1):
    fig, axes = plt.subplots(3, 1, figsize=(9, 9))
    print("\n| Объект | ε | Шагов до остановки | Конечная ошибка |")
    for ax, plant in zip(axes, (1, 2, 3)):
        label, title, _, xlabel = PLANTS[plant]
        rows, m = run_sim(exe, ["--plant", plant, "--mode", "B", "--eps", eps, "--setpoint", 40],
                          os.path.join(dirs["results"], f"{label}_modeB.csv"))
        x = xs(rows, plant == 3)
        ax.plot(x, [r["y"] for r in rows], color="tab:blue", linewidth=2, marker="o", markersize=3,
                label="y(t)")
        ax.axhspan(40 - eps, 40 + eps, color="tab:green", alpha=0.25, label=f"коридор ±ε, ε = {eps}")
        ax.axvline(x[-1], color="tab:red", linestyle=":", label="остановка симуляции")
        ax.set_title(f"Режим Б — {title}", fontsize=10, fontweight="bold")
        ax.set_xlabel(xlabel)
        ax.set_ylabel("y(t)")
        ax.grid(True, linestyle=":", alpha=0.6)
        ax.legend(loc="lower right", fontsize=8)
        print(f"| {label} | {eps} | {m['steps']} | {m['final_error']} |")
    fig.tight_layout()
    path = os.path.join(dirs["images"], "modeB.png")
    fig.savefig(path, dpi=130, bbox_inches="tight")
    print(f"[OK] {path}")
    if show:
        plt.show()
    plt.close(fig)


def read_rows(stream):
    return [{key: float(value) for key, value in row.items()}
            for row in csv.DictReader(stream)]


def plot_series(series, out, show, title, use_time):
    fig, ax_y, ax_u = axes_pair(title or "Переходные процессы",
                                TIME_AXIS if use_time else STEP_AXIS)
    for name, rows in series:
        x = xs(rows, use_time)
        ax_y.plot(x, [r["y"] for r in rows], linewidth=2, label=name)
        ax_u.plot(x, [r["u"] for r in rows], linewidth=1.5)
        if rows:
            ax_y.axhline(rows[0]["w"], color="black", linestyle="--", linewidth=0.8,
                         label=f"w = {rows[0]['w']:g}")
    finish(fig, ax_y, out, show)


def plot_custom(files, out, show, title=None, use_time=False):
    series = []
    for path in files:
        with open(path, newline="") as stream:
            name = "y(t)" if len(files) == 1 else os.path.basename(path)
            series.append((name, read_rows(stream)))
    plot_series(series, out, show, title, use_time)


def plot_from_stdin(out, show):
    """Read title, axis identifier and CSV rows directly from PidControl."""
    title = sys.stdin.readline().rstrip("\r\n")
    axis = sys.stdin.readline().strip()
    if axis not in ("step", "time"):
        raise ValueError("Invalid axis in plot data")
    plot_series([("y(t)", read_rows(sys.stdin))], out, show, title, axis == "time")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", help="путь к PidControl(.exe)")
    ap.add_argument("--root", default=".", help="каталог task_03 (по умолчанию текущий)")
    ap.add_argument("--show", action="store_true", help="показать окна с графиками")
    ap.add_argument("--stdin", action="store_true", help="получить данные графика из стандартного ввода")
    ap.add_argument("--csv", nargs="+", help="построить график по готовым CSV")
    ap.add_argument("--out", help="сохранить график из --csv в файл (с --show по умолчанию не сохраняется)")
    ap.add_argument("--title", help="заголовок графика для --csv")
    ap.add_argument("--time", action="store_true", help="для --csv: по оси X время t, а не номер шага")
    args = ap.parse_args()

    if args.stdin:
        plot_from_stdin(args.out or (None if args.show else "plot.png"), args.show)
        return

    if args.csv:
        out = args.out or (None if args.show else "plot.png")
        plot_custom(args.csv, out, args.show, args.title, args.time)
        return

    exe = os.path.abspath(find_exe(args.exe))
    dirs = {"results": os.path.join(args.root, "doc", "results"),
            "images": os.path.join(args.root, "doc", "images")}
    for d in dirs.values():
        os.makedirs(d, exist_ok=True)

    for plant in PLANTS:
        plot_setpoints(exe, plant, dirs, args.show)
    for plant in PLANTS:
        plot_tuning(exe, plant, dirs, args.show)
    plot_mode_b(exe, dirs, args.show)


if __name__ == "__main__":
    main()
