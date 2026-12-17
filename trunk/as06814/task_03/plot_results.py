"""Построение графиков переходных процессов по CSV-файлам симуляции.

Скрипт читает файлы, созданные run_all.bat в корне task_03, и сохраняет
три стандартных PNG-изображения в doc/img, совмещённый график сравнения
объектов (models_overlay.png), а также график пользовательского запуска
(custom_result.png), если соответствующий CSV существует.

На каждом рисунке выводятся выход объекта, сигнал управления и ошибка
регулирования e(t) = w - y, а также коридор допуска, зоны насыщения
исполнительного механизма и метрики качества (перерегулирование,
время установления, интегральная абсолютная ошибка IAE).
Требуется matplotlib.
"""

import csv
import os
from pathlib import Path

import matplotlib.pyplot as plt

TIME_AXIS_LABEL = "Время t, с"
OUTPUT_LABEL = "Выход y(t)"
CONTROL_LABEL = "Управление u(t)"
ERROR_LABEL = "Ошибка e(t) = w − y"
ERROR_PLOT_TITLE = "Ошибка e(t)"
SATURATION_LABEL = "Насыщение u"
TOLERANCE_PERCENT = 2.0
MODEL_EPS = 0.05
CONTROL_LIMIT = 10.0
ZERO_EPS = 1e-9
COLOR_W = "black"
COLOR_ERROR = "#8e44ad"
COLOR_SATURATION = "#c0392b"


def read_trace(csv_path: Path):
    """Читает временной ряд из CSV и возвращает t, w, y, u, e."""
    with csv_path.open("r", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    t = [float(r["time"]) for r in rows]
    w = [float(r["setpoint"]) for r in rows]
    y = [float(r["output"]) for r in rows]
    u = [float(r["control"]) for r in rows]
    e = [float(r["error"]) for r in rows]
    return t, w, y, u, e


def compute_metrics(t, w, y, e, band=None):
    """Считает перерегулирование, время установления и IAE.

    Если band не задан, коридор берётся как 2 % от уставки.
    """
    w_ref = w[-1]
    if band is None:
        band = abs(w_ref) * TOLERANCE_PERCENT / 100.0

    overshoot = 0.0
    if abs(w_ref) > ZERO_EPS:
        peak = max(y)
        overshoot = max(0.0, (peak - w_ref) / abs(w_ref) * 100.0)

    settling = None
    outside = [i for i, ei in enumerate(e) if abs(ei) > band]
    if not outside:
        settling = t[0]
    elif outside[-1] + 1 < len(t):
        settling = t[outside[-1]]

    iae = 0.0
    for i in range(1, len(t)):
        iae += 0.5 * (abs(e[i]) + abs(e[i - 1])) * (t[i] - t[i - 1])
    return overshoot, settling, iae


def metrics_label(t, w, y, e, band=None):
    """Формирует короткую строку метрик для легенды."""
    overshoot, settling, iae = compute_metrics(t, w, y, e, band)
    settling_text = f"{settling:.1f} с" if settling is not None else "не уст."
    return f"перерег. {overshoot:.1f} %, t_уст {settling_text}, IAE {iae:.2f}"


def saturation_spans(t, u):
    """Возвращает интервалы времени, где управление упирается в предел."""
    spans = []
    start = None
    for i, ui in enumerate(u):
        hit = abs(ui) >= CONTROL_LIMIT - ZERO_EPS
        if hit and start is None:
            start = t[i]
        elif not hit and start is not None:
            spans.append((start, t[i]))
            start = None
    if start is not None:
        spans.append((start, t[-1]))
    return spans


def shade_control_area(ax, t, u):
    """Помечает зоны насыщения управления и подписывает их один раз."""
    label = SATURATION_LABEL
    if label in ax.get_legend_handles_labels()[1]:
        label = None
    for start, end in saturation_spans(t, u):
        if end - start > ZERO_EPS:
            ax.axvspan(
                start,
                end,
                color=COLOR_SATURATION,
                alpha=0.15,
                linewidth=0,
                label=label,
            )
            label = None


def draw_tolerance_band(ax, t, w, color, alpha, band=None):
    """Заливает коридор допуска вокруг уставки."""
    if band is None:
        band = abs(w[-1]) * TOLERANCE_PERCENT / 100.0
    ax.fill_between(
        t,
        [wi - band for wi in w],
        [wi + band for wi in w],
        color=color,
        alpha=alpha,
        linewidth=0,
    )


def plot_tuning_steps(root_dir: Path, img_dir: Path):
    """Строит графики этапов настройки П-, ПИ- и ПИД-регуляторов."""
    stages = [
        ("tune_p.csv", "П", "П-регулятор (Kp=2.0, Ki=0, Kd=0)", "#c0392b"),
        ("tune_pi.csv", "ПИ", "ПИ-регулятор (Kp=2.0, Ki=0.5, Kd=0)", "#2980b9"),
        ("tune_pid.csv", "ПИД", "ПИД-регулятор (Kp=2.0, Ki=0.5, Kd=0.05)", "#27ae60"),
    ]

    fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(10, 10), sharex=True)
    plotted = False
    for fname, short, label, color in stages:
        path = root_dir / fname
        if not path.exists():
            print(f"Предупреждение: файл {fname} не найден, график пропущен.")
            continue
        t, w, y, u, e = read_trace(path)
        ax1.plot(t, y, label=label, color=color, linewidth=2)
        ax2.plot(t, u, label=label, color=color, linewidth=1.6)
        ax3.plot(t, e, label=f"{short}: {metrics_label(t, w, y, e)}", color=color, linewidth=1.6)
        shade_control_area(ax2, t, u)
        plotted = True

    if not plotted:
        plt.close(fig)
        return

    draw_tolerance_band(ax1, t, w, COLOR_W, 0.10)
    ax1.plot(t, w, "--", color=COLOR_W, label="Уставка w = 5.0")
    ax1.set_title("Этапы настройки регулятора на объекте 3.2 (Вариант 14)")
    ax1.set_ylabel(OUTPUT_LABEL)
    ax1.grid(True)
    ax1.legend()

    ax2.set_ylabel(CONTROL_LABEL)
    ax2.grid(True)
    ax2.legend()

    ax3.axhline(0.0, color=COLOR_W, linewidth=1)
    ax3.set_xlabel(TIME_AXIS_LABEL)
    ax3.set_ylabel(ERROR_LABEL)
    ax3.grid(True)
    ax3.legend(fontsize=8)

    fig.tight_layout()
    fig.savefig(img_dir / "tuning_stages.png", dpi=150)
    plt.close(fig)


def plot_different_setpoints(root_dir: Path, img_dir: Path):
    """Строит переходные процессы для трёх различных уставок."""
    cases = [
        ("setpoint_3.csv", "w = 3.0", "#16a085"),
        ("setpoint_5.csv", "w = 5.0", "#2980b9"),
        ("setpoint_8.csv", "w = 8.0", "#c0392b"),
    ]

    fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(10, 10), sharex=True)
    plotted = False
    for fname, label, color in cases:
        path = root_dir / fname
        if not path.exists():
            print(f"Предупреждение: файл {fname} не найден, график пропущен.")
            continue
        t, w, y, u, e = read_trace(path)
        ax1.plot(t, y, label=f"{OUTPUT_LABEL} ({label})", color=color, linewidth=2)
        ax1.plot(t, w, ":", color=color, linewidth=1.2)
        draw_tolerance_band(ax1, t, w, color, 0.08)
        ax2.plot(t, u, label=f"{CONTROL_LABEL} ({label})", color=color, linewidth=1.6)
        shade_control_area(ax2, t, u)
        ax3.plot(t, e, label=f"{label}: {metrics_label(t, w, y, e)}", color=color, linewidth=1.6)
        plotted = True

    if not plotted:
        plt.close(fig)
        return

    ax1.set_title("Переходные процессы при разных заданных значениях (ПИД, Model 3.2)")
    ax1.set_ylabel(OUTPUT_LABEL)
    ax1.grid(True)
    ax1.legend(fontsize=8)

    ax2.set_ylabel(CONTROL_LABEL)
    ax2.grid(True)
    ax2.legend(fontsize=8)

    ax3.axhline(0.0, color=COLOR_W, linewidth=1)
    ax3.set_xlabel(TIME_AXIS_LABEL)
    ax3.set_ylabel(ERROR_LABEL)
    ax3.grid(True)
    ax3.legend(fontsize=8)

    fig.tight_layout()
    fig.savefig(img_dir / "setpoints_comparison.png", dpi=150)
    plt.close(fig)


def plot_plant_comparison(root_dir: Path, img_dir: Path):
    """Сравнивает работу САУ с моделями 1.4, 2.8 и 3.2."""
    fig, axes = plt.subplots(2, 3, figsize=(16, 9), sharex="col")
    (ax14, ax28, ax32), (e14, e28, e32) = axes
    plotted = False

    path14 = root_dir / "model14_mode_a.csv"
    if path14.exists():
        t0, w0, y0, _, err0 = read_trace(path14)
        ax14.plot(t0, y0, label=OUTPUT_LABEL, color="#c0392b", linewidth=2)
        ax14.plot(t0, w0, "--", label="Уставка w = 1.0", color=COLOR_W)
        draw_tolerance_band(ax14, t0, w0, COLOR_W, 0.10)
        e14.plot(t0, err0, label=metrics_label(t0, w0, y0, err0), color="#c0392b", linewidth=1.6)
        e14.axhline(0.0, color=COLOR_W, linewidth=1)
        ax14.set_title("Model 1.4, режим А\n(реакция на приращение u)")
        e14.set_title(ERROR_PLOT_TITLE)
        e14.set_xlabel(TIME_AXIS_LABEL)
        e14.set_ylabel("e(t)")
        e14.grid(True)
        e14.legend(fontsize=8)
        ax14.set_ylabel("y(t)")
        ax14.grid(True)
        ax14.legend()
        plotted = True
    else:
        print("Предупреждение: файл model14_mode_a.csv не найден.")

    path28 = root_dir / "model28_mode_b.csv"
    if path28.exists():
        t1, w1, y1, _, err1 = read_trace(path28)
        ax28.plot(t1, y1, label=OUTPUT_LABEL, color="#8e44ad", linewidth=2)
        ax28.plot(t1, w1, "--", label="Уставка w = 1.0", color=COLOR_W)
        draw_tolerance_band(ax28, t1, w1, COLOR_W, 0.10, MODEL_EPS)
        e28.plot(t1, err1, label=metrics_label(t1, w1, y1, err1, MODEL_EPS), color="#8e44ad", linewidth=1.6)
        e28.axhline(0.0, color=COLOR_W, linewidth=1)
        ax28.set_title(f"Model 2.8, режим Б\nостанов t={t1[-1]:.1f} с, |e|<=0.05")
        e28.set_title(ERROR_PLOT_TITLE)
        e28.set_xlabel(TIME_AXIS_LABEL)
        e28.set_ylabel("e(t)")
        e28.grid(True)
        e28.legend(fontsize=8)
        ax28.set_ylabel("y(t)")
        ax28.grid(True)
        ax28.legend()
        plotted = True
    else:
        print("Предупреждение: файл model28_mode_b.csv не найден.")

    path32 = root_dir / "model32_mode_b.csv"
    if path32.exists():
        t2, w2, y2, _, err2 = read_trace(path32)
        ax32.plot(t2, y2, label=OUTPUT_LABEL, color="#e67e22", linewidth=2)
        ax32.plot(t2, w2, "--", label="Уставка w = 5.0", color=COLOR_W)
        draw_tolerance_band(ax32, t2, w2, COLOR_W, 0.10, MODEL_EPS)
        e32.plot(t2, err2, label=metrics_label(t2, w2, y2, err2, MODEL_EPS), color="#e67e22", linewidth=1.6)
        e32.axhline(0.0, color=COLOR_W, linewidth=1)
        ax32.set_title(f"Model 3.2, режим Б\nостанов t={t2[-1]:.1f} с, |e|<=0.05")
        e32.set_title(ERROR_PLOT_TITLE)
        e32.set_xlabel(TIME_AXIS_LABEL)
        e32.set_ylabel("e(t)")
        e32.grid(True)
        e32.legend(fontsize=8)
        ax32.set_ylabel("y(t)")
        ax32.grid(True)
        ax32.legend()
        plotted = True
    else:
        print("Предупреждение: файл model32_mode_b.csv не найден.")

    if not plotted:
        plt.close(fig)
        return

    fig.tight_layout()
    fig.savefig(img_dir / "models_comparison.png", dpi=150)
    plt.close(fig)


def plot_models_overlay(root_dir: Path, img_dir: Path):
    """Строит выходы и ошибки трёх объектов на одной координатной плоскости."""
    models = [
        ("model14_mode_a.csv", "Model 1.4", "#c0392b"),
        ("model28_mode_b.csv", "Model 2.8", "#8e44ad"),
        ("model32_mode_b.csv", "Model 3.2", "#e67e22"),
    ]

    fig, ax = plt.subplots(figsize=(11, 7))
    plotted = False
    for fname, label, color in models:
        path = root_dir / fname
        if not path.exists():
            print(f"Предупреждение: файл {fname} не найден, график пропущен.")
            continue
        t, w, y, _, e = read_trace(path)
        ax.plot(t, y, color=color, linewidth=2, label=f"{label}: y(t), w = {w[-1]:g}")
        ax.plot(t, e, color=color, linewidth=1.5, linestyle="--", label=f"{label}: e(t)")
        plotted = True

    if not plotted:
        plt.close(fig)
        return

    ax.axhline(0.0, color=COLOR_W, linewidth=1)
    ax.set_title("Совмещённое сравнение объектов: выходы и ошибки на одной плоскости")
    ax.set_xlabel(TIME_AXIS_LABEL)
    ax.set_ylabel("y(t), e(t)")
    ax.grid(True)
    ax.legend(fontsize=8)

    fig.tight_layout()
    fig.savefig(img_dir / "models_overlay.png", dpi=150)
    plt.close(fig)


def plot_custom_run(root_dir: Path, img_dir: Path):
    """Строит график для CSV-файла пользовательского запуска."""
    csv_name = os.environ.get("CUSTOM_CSV", "custom_result.csv")
    path = Path(csv_name)
    if not path.is_absolute():
        path = root_dir / path
    if not path.exists():
        return

    t, w, y, u, e = read_trace(path)
    if not t:
        print("Предупреждение: файл пользовательского запуска пуст.")
        return

    fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(10, 9), sharex=True)

    ax1.plot(t, y, label=OUTPUT_LABEL, color="#0077b6", linewidth=2)
    ax1.plot(t, w, "--", label=f"Уставка w = {w[0]:g}", color=COLOR_W)
    draw_tolerance_band(ax1, t, w, "#0077b6", 0.12)
    ax1.set_title(
        f"Пользовательский запуск: w = {w[0]:g}, "
        f"конечное время t = {t[-1]:.1f} с\n{metrics_label(t, w, y, e)}"
    )
    ax1.set_ylabel(OUTPUT_LABEL)
    ax1.grid(True)
    ax1.legend()

    ax2.plot(t, u, label=CONTROL_LABEL, color="#e67e22", linewidth=1.8)
    shade_control_area(ax2, t, u)
    ax2.set_ylabel(CONTROL_LABEL)
    ax2.grid(True)
    ax2.legend()

    ax3.plot(t, e, label=ERROR_LABEL, color=COLOR_ERROR, linewidth=1.8)
    ax3.axhline(0.0, color=COLOR_W, linewidth=1)
    ax3.set_xlabel(TIME_AXIS_LABEL)
    ax3.set_ylabel(ERROR_LABEL)
    ax3.grid(True)
    ax3.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "custom_result.png", dpi=150)
    plt.close(fig)


def main():
    """Точка входа: читает CSV и сохраняет графики."""
    root = Path(__file__).resolve().parent
    img_dir = root / "doc" / "img"
    img_dir.mkdir(parents=True, exist_ok=True)

    plot_tuning_steps(root, img_dir)
    plot_different_setpoints(root, img_dir)
    plot_plant_comparison(root, img_dir)
    plot_models_overlay(root, img_dir)
    plot_custom_run(root, img_dir)
    print("Графики успешно сохранены в doc/img/.")


if __name__ == "__main__":
    main()
