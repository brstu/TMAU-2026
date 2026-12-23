"""Графики для отчёта или отдельного расчёта из консольного меню."""
import csv
import sys
import webbrowser
from pathlib import Path

import matplotlib
if "--open" not in sys.argv:
    matplotlib.use("Agg")
import matplotlib.pyplot as plt


def load(path):
    """Добавить конечную точку после последнего шага."""
    with path.open(encoding="utf-8") as file:
        rows = list(csv.DictReader(file))
    if not rows:
        return None
    t = [float(r["t_s"]) for r in rows]
    y = [float(r["y_C"]) for r in rows]
    if not rows[0]["u"]:
        return t, y, [], float(rows[0]["w_C"])
    u = [float(r["u"]) for r in rows]
    t.append(t[-1] + float(rows[-1]["dt_s"]))
    y.append(float(rows[-1]["y_next_C"]))
    return t, y, u, float(rows[0]["w_C"])


def draw(paths, title, end, output):
    """Сопоставить температуру и управляющее воздействие на общей оси времени."""
    fig, (top, bottom) = plt.subplots(2, 1, figsize=(9, 5.7), sharex=True,
                                     gridspec_kw={"height_ratios": [2, 1]}, layout="constrained")
    top.set_title(title, loc="left", weight="bold", pad=14)
    for path, color in zip(paths, ["#08786f", "#2957b6", "#ca5315"]):
        data = load(path)
        if data is None:
            print("Начальная температура уже в допуске. Шагов нет.")
            plt.close(fig)
            return
        t, y, u, w = data
        top.axhline(w, color=color, ls="--", alpha=0.55, lw=1)
        top.plot(t, y, marker=None if u else "o", color=color, lw=2, label=f"{w:g} °C")
        if u:
            bottom.stairs(u, t, baseline=None, color=color, lw=1.6)
        else:
            bottom.text(0.5, 0.5, "Начальная температура уже в допуске", ha="center",
                        va="center", transform=bottom.transAxes)
    top.legend(ncol=3, loc="lower right")
    top.set_ylabel("Температура, °C")
    bottom.set_ylabel("Управление u")
    bottom.set_xlabel("Время, с")
    bottom.set_xlim(0, end or t[-1] or 1)
    for ax in (top, bottom):
        ax.grid(alpha=0.2)
        ax.spines[["top", "right"]].set_visible(False)
    fig.savefig(output, dpi=160)
    plt.close(fig)


def draw_result(source, output):
    """Показать состояние после шага k и сигнал, применённый на этом шаге."""
    from matplotlib.ticker import MaxNLocator

    data = load(source)
    if data is None:
        raise ValueError("CSV не содержит начального состояния")
    _, y, u, target = data
    steps = range(len(y))
    fig, temp = plt.subplots(figsize=(12.4, 7.25), layout="constrained")
    control = temp.twinx()
    temp.set_title("Результаты моделирования ПИД-регулятора", fontsize=16, pad=10)
    temp.set_xlabel("Номер шага", fontsize=13)
    temp.set_ylabel("Температура (°C)", fontsize=13)
    control.set_ylabel("Управляющее воздействие u(t)", fontsize=13)
    temp.xaxis.set_major_locator(MaxNLocator(nbins=6, integer=True, min_n_ticks=1))
    temp.grid(True, linestyle="--", color="0.82", linewidth=0.8)
    last = max(1, len(u))
    temp.set_xlim(-0.05 * last, 1.05 * last)
    reference, = temp.plot([0, last], [target, target], "r--", lw=2.6,
                           label="Заданная температура")
    actual, = temp.plot(steps, y, color="green", lw=2.6, marker=None if u else "o",
                        label="Фактическая температура")
    lines = [reference, actual]
    if u:
        # В точке 0 показано начальное управление u[-1] = 0.
        # Точке k+1 соответствуют y[k+1] и создавший его сигнал u[k].
        signal, = control.plot(steps, [0.0, *u], color="blue", lw=2.6,
                               label="Управляющее воздействие ПИД-регулятора")
        lines.append(signal)
    else:
        control.set_yticks([])
        control.set_ylabel("")
        temp.text(0.5, 0.8, "Начальная температура уже в допуске",
                  transform=temp.transAxes, ha="center")
    control.legend(handles=lines, loc="lower right", framealpha=0.96, fontsize=10)
    fig.savefig(output, dpi=120)
    return fig


def display_result(source, show):
    """Показать окно Matplotlib, при отсутствии GUI открыть PNG в браузере."""
    image = source.with_suffix(".png").resolve()
    gui = False
    if show:
        try:
            plt.switch_backend("TkAgg")
            gui = True
        except Exception as exc:
            print(f"Окно TkAgg недоступно: {exc}")
            plt.switch_backend("Agg")
    try:
        fig = draw_result(source, image)
    except (ImportError, RuntimeError) as exc:
        if not gui:
            raise
        print(f"Не удалось создать окно: {exc}")
        plt.switch_backend("Agg")
        gui = False
        fig = draw_result(source, image)
    print(f"График сохранён: {image}", flush=True)
    if show and gui:
        try:
            manager = fig.canvas.manager
            manager.set_window_title("ПИД-регулятор — результаты расчёта")
            window = manager.window
            window.deiconify()
            window.lift()
            window.attributes("-topmost", True)
            window.after(600, lambda: window.attributes("-topmost", False))
            print("Закройте окно графика для продолжения расчётов.", flush=True)
            plt.show(block=True)
            return
        except Exception as exc:
            print(f"Не удалось показать график: {exc}")
    plt.close(fig)
    if show:
        print("Пробую открыть график в браузере.", flush=True)
        page = image.with_suffix(".html")
        page.write_text(
            '<!doctype html><meta charset="utf-8"><title>ПИД-регулятор</title>'
            '<style>body{margin:0}img{width:100%;height:100vh;object-fit:contain}</style>'
            f'<img alt="График" src="{image.as_uri()}?v={image.stat().st_mtime_ns}">',
            encoding="utf-8")
        if not webbrowser.open(page.as_uri()):
            print(f"Откройте файл вручную: {image}")


if __name__ == "__main__":
    if len(sys.argv) > 1:
        display_result(Path(sys.argv[1]), "--open" in sys.argv)
    else:
        doc = Path(__file__).resolve().parents[1] / "doc"
        for i, (name, end) in enumerate([("1.8   Линейная модель", 4),
                                         ("2.10   Нелинейная модель", 12),
                                         ("3.2   Дифференциальная модель", 60)], 1):
            draw([doc / f"m{i}_{w}.csv" for w in (30, 50, 80)], name, end, doc / f"m{i}.png")
