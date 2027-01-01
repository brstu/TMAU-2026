import csv
import glob
import os
import re

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

CURVE_COLORS = ["#1f77b4", "#ff7f0e", "#9467bd", "#d62728"]
FREE_RESPONSE_COLOR = "#2ca02c"
TIME_LABEL = "Время t, с"
Y_AXIS_LABEL = "Выход y(t)"
U_AXIS_LABEL = "Управление u(t)"
LEGEND_LOCATION = "lower right"
SAVED_MESSAGE = "  сохранено: %s"

def load_journal(path):
    journal = {"time": [], "setpoint": [], "output": [], "error": [], "control": []}
    with open(path, newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            journal["time"].append(float(row["time"]))
            journal["setpoint"].append(float(row["setpoint"]))
            journal["output"].append(float(row["output"]))
            journal["error"].append(float(row["error"]))
            journal["control"].append(float(row["control"]))
    return journal

def setpoint_from_name(path):
    match = re.search(r"_w(-?\d+(?:\.\d+)?)\.csv$", os.path.basename(path))
    if match:
        return float(match.group(1))
    return 0.0

def plot_transients_of_plant(model, closed_paths, free_path, out_dir):
    figure, axes = plt.subplots(
        2, 1, sharex=True, figsize=(9, 7),
        gridspec_kw={"height_ratios": [2.0, 1.0]},
    )

    ordered = sorted(closed_paths, key=setpoint_from_name)
    for index, path in enumerate(ordered):
        journal = load_journal(path)
        w = setpoint_from_name(path)
        color = CURVE_COLORS[index % len(CURVE_COLORS)]
        axes[0].plot(journal["time"], journal["output"], color=color, linewidth=1.8,
                     label="y(t) при w = %g" % w)
        axes[0].axhline(w, color=color, linestyle=":", linewidth=1.0, alpha=0.7)
        axes[1].plot(journal["time"], journal["control"], color=color, linewidth=1.4,
                     label="u(t) при w = %g" % w)

    if free_path:
        journal = load_journal(free_path)
        axes[0].plot(journal["time"], journal["output"], color=FREE_RESPONSE_COLOR,
                     linestyle="--", linewidth=1.6, label="объект без регулятора")

    axes[0].set_ylabel(Y_AXIS_LABEL)
    axes[0].set_title("Семейство переходных процессов, %s" % model)
    axes[0].grid(True, alpha=0.3)
    axes[0].legend(fontsize=8, loc=LEGEND_LOCATION)
    axes[1].set_ylabel(U_AXIS_LABEL)
    axes[1].set_xlabel(TIME_LABEL)
    axes[1].grid(True, alpha=0.3)
    axes[1].legend(fontsize=8, loc=LEGEND_LOCATION)
    figure.tight_layout()

    out_path = os.path.join(out_dir, "transient_%s.png" % model)
    figure.savefig(out_path, dpi=170, bbox_inches="tight")
    plt.close(figure)
    print(SAVED_MESSAGE % out_path)

def plot_gain_tuning(doc_dir, out_dir):
    # Ищем файлы с разными типами регуляторов для одной модели
    # Формат: {model}_{type}_w{setpoint}.csv или {model}_{type}_modeB_w{setpoint}.csv
    p_files = glob.glob(os.path.join(doc_dir, "*_p_w*.csv"))
    pi_files = glob.glob(os.path.join(doc_dir, "*_pi_w*.csv"))
    pid_files = glob.glob(os.path.join(doc_dir, "*_pid_w*.csv"))
    
    # Берём первые найденные файлы для каждого типа (предполагаем w=1)
    stages = []
    if p_files:
        stages.append((p_files[0], "П-регулятор (Ki = 0, Kd = 0)", "#e67e22"))
    if pi_files:
        stages.append((pi_files[0], "ПИ-регулятор (Kd = 0)", "#2980b9"))
    if pid_files:
        stages.append((pid_files[0], "ПИД-регулятор", "#27ae60"))
    
    if len(stages) < 2:
        print("  файлы этапов настройки не найдены, график пропущен")
        return

    figure, axes = plt.subplots(
        2, 1, sharex=True, figsize=(9, 7),
        gridspec_kw={"height_ratios": [2.0, 1.0]},
    )
    first = load_journal(stages[0][0])
    w = first["setpoint"][0]
    for path, label, color in stages:
        journal = load_journal(path)
        axes[0].plot(journal["time"], journal["output"], color=color, linewidth=2.0,
                     label=label)
        axes[1].plot(journal["time"], journal["control"], color=color, linewidth=1.6,
                     label=label)
    axes[0].axhline(w, color="black", linestyle="--", linewidth=1.0,
                    label="задание w = %g" % w)
    axes[0].set_ylabel(Y_AXIS_LABEL)
    axes[0].set_title("Последовательная настройка: П -> ПИ -> ПИД")
    axes[0].grid(True, alpha=0.3)
    axes[0].legend(fontsize=8, loc=LEGEND_LOCATION)
    axes[1].set_ylabel(U_AXIS_LABEL)
    axes[1].set_xlabel(TIME_LABEL)
    axes[1].grid(True, alpha=0.3)
    axes[1].legend(fontsize=8, loc=LEGEND_LOCATION)
    figure.tight_layout()

    out_path = os.path.join(out_dir, "tuning_stages.png")
    figure.savefig(out_path, dpi=170, bbox_inches="tight")
    plt.close(figure)
    print(SAVED_MESSAGE % out_path)

def plot_settling_run(doc_dir, out_dir):
    # Ищем файлы режима Б
    mode_b_files = glob.glob(os.path.join(doc_dir, "*_modeB_w*.csv"))
    if not mode_b_files:
        print("  файл режима Б не найден, график пропущен")
        return

    path = mode_b_files[0]
    journal = load_journal(path)
    figure, axes = plt.subplots(
        2, 1, sharex=True, figsize=(9, 7),
        gridspec_kw={"height_ratios": [2.0, 1.0]},
    )
    axes[0].plot(journal["time"], journal["output"], color=CURVE_COLORS[0],
                 linewidth=2.0, label="y(t)")
    axes[0].axhline(journal["setpoint"][0], color="black", linestyle="--",
                    linewidth=1.0, label="задание w")
    axes[0].plot(journal["time"][-1], journal["output"][-1], "o", color="#d62728",
                 markersize=6, label="останов на t = %.2f с" % journal["time"][-1])
    axes[0].set_ylabel(Y_AXIS_LABEL)
    axes[0].set_title("Режим Б: завершение прогона в зоне порога ошибки")
    axes[0].grid(True, alpha=0.3)
    axes[0].legend(fontsize=8, loc=LEGEND_LOCATION)
    axes[1].plot(journal["time"], journal["error"], color="#d62728", linewidth=1.6,
                 label="e(t)")
    axes[1].axhline(0.0, color="black", linewidth=0.8)
    axes[1].set_ylabel("Ошибка e(t)")
    axes[1].set_xlabel(TIME_LABEL)
    axes[1].grid(True, alpha=0.3)
    axes[1].legend(fontsize=8, loc=LEGEND_LOCATION)
    figure.tight_layout()

    out_path = os.path.join(out_dir, "mode_b.png")
    figure.savefig(out_path, dpi=170, bbox_inches="tight")
    plt.close(figure)
    print(SAVED_MESSAGE % out_path)

def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    doc_dir = os.path.normpath(os.path.join(script_dir, "..", "doc"))
    out_dir = os.path.join(doc_dir, "img")
    os.makedirs(out_dir, exist_ok=True)

    groups = {}
    for path in glob.glob(os.path.join(doc_dir, "*_pid_w*.csv")):
        model = os.path.basename(path).split("_pid_w")[0]
        groups.setdefault(model, []).append(path)

    free_by_model = {}
    for path in glob.glob(os.path.join(doc_dir, "*_openloop.csv")):
        model = os.path.basename(path).replace("_openloop.csv", "")
        free_by_model[model] = path

    for model, paths in sorted(groups.items()):
        plot_transients_of_plant(model, paths, free_by_model.get(model), out_dir)
    plot_gain_tuning(doc_dir, out_dir)
    plot_settling_run(doc_dir, out_dir)
    print("Готово.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())