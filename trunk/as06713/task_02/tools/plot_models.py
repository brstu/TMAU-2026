"""Native Matplotlib figures for the three variant-20 models."""
import os

def show(data, reports, check=False):
    import matplotlib
    matplotlib.use("Agg" if check else "TkAgg")
    import matplotlib.pyplot as plt
    from matplotlib.ticker import MaxNLocator
    from matplotlib.widgets import Button

    plt.rcParams.update({
        "font.family": "DejaVu Sans", "font.size": 10,
        "axes.titlesize": 12, "axes.labelsize": 10,
        "figure.facecolor": "#f4f6f9", "axes.facecolor": "white",
        "axes.spines.top": False, "axes.spines.right": False,
        "axes.edgecolor": "#adbac7", "axes.labelcolor": "#253d52",
        "text.color": "#253d52", "xtick.color": "#4c6376",
        "ytick.color": "#4c6376", "savefig.facecolor": "#f4f6f9",
        "grid.color": "#dfe6ee", "grid.alpha": 0.8,
        "keymap.back": [], "keymap.forward": [],
    })
    configs = [
        ("1.10", "Линейная модель с задержкой входа",
         "a₁ = 0,8    b₁ = 0,5    b₂ = 0,2    |    Корень z = 0,8, система устойчива"),
        ("2.4", "Нелинейная логарифмическая модель",
         "a = 0,7    b = 0,8    |    y[k+1] = a·y[k]·cos(y[k]) + b·ln(1 + |u[k]|)"),
        ("3.8", "Дифференциальная модель · метод Эйлера",
         "a₁ = 0,5    a₂ = 0,05    b = 1    |    Шаг h = 0,1"),
    ]
    fig, axes = plt.subplots(1, 3, figsize=(13.2, 5.6))
    heading = fig.suptitle("", x=0.055, ha="left",
                          fontsize=17, fontweight="bold", y=0.965)
    details = fig.text(0.055, 0.865, "", fontsize=10, color="#516b80")
    fig.text(0.055, 0.09, "ТиМАУ  ·  Лабораторная работа 2  ·  Вариант 20  ·  Масюк А. М.",
             fontsize=9, color="#617b8f")
    fig.text(0.945, 0.09, "y(0) = 0  ·  40 шагов", ha="right",
             fontsize=9, color="#617b8f")
    fig.subplots_adjust(left=0.065, right=0.975, top=0.73, bottom=0.23, wspace=0.34)
    previous = Button(fig.add_axes([0.38, 0.015, 0.07, 0.055]), "←", color="#e4ebf3",
                      hovercolor="#d2e0ef")
    following = Button(fig.add_axes([0.55, 0.015, 0.07, 0.055]), "→", color="#e4ebf3",
                       hovercolor="#d2e0ef")
    position = fig.text(0.5, 0.04, "", va="center", ha="center",
                        fontsize=10, fontweight="bold")
    current = [0]

    def draw(index):
        current[0] = index % len(configs)
        number, title, parameters = configs[current[0]]
        model = current[0] + 1
        fig.canvas.manager.set_window_title(f"Модель {number} — Вариант 20")
        heading.set_text(f"Модель {number}  ·  {title}")
        details.set_text(parameters)
        position.set_text(f"{model} / 3")
        for axis, rows, label in zip(axes, data[model],
                                     ("Ступенчатое воздействие", "Единичный импульс",
                                      "Гармоническое воздействие")):
            axis.clear()
            time = [float(r["Time"]) for r in rows]
            inputs = [float(r["u_tau"]) for r in rows]
            outputs = [float(r["y_tau"]) for r in rows]
            axis.plot(time, inputs, "--", linewidth=1.6, color="#c37435", label="Вход u")
            axis.plot(time, outputs, "-o", linewidth=2, markersize=3,
                      color="#2875a8", label="Выход y")
            axis.set_title(label, loc="left", pad=15)
            axis.set_xlabel("Время t" if model == 3 else "Шаг k")
            axis.set_ylabel("Значение сигнала")
            axis.grid(True)
            axis.set_axisbelow(True)
            axis.xaxis.set_major_locator(MaxNLocator(5, integer=model != 3))
            axis.yaxis.set_major_locator(MaxNLocator(6))
            axis.margins(x=0.03, y=0.14)
            axis.legend(loc="best", frameon=True, facecolor="white", framealpha=0.95,
                        edgecolor="#e1e6ec", fontsize=9)
        fig.canvas.draw_idle()

    previous.on_clicked(lambda event: draw(current[0] - 1))
    following.on_clicked(lambda event: draw(current[0] + 1))

    def key(event):
        if event.key in ("left", "right"):
            draw(current[0] + (1 if event.key == "right" else -1))

    fig.canvas.mpl_connect("key_press_event", key)
    # Keep widget objects alive for the lifetime of the window.
    fig._model_navigation = (previous, following)
    for index, (number, _, _) in enumerate(configs):
        draw(index)
        fig.savefig(reports / f"model_{number}.png", dpi=170)
    draw(0)
    if check:
        plt.close("all")
    else:
        from coverage_window import open_report
        report_window = open_report(fig.canvas.manager.window, reports)
        fig._coverage_window = report_window
        # Optional short preview used to verify native windows during development.
        delay = os.environ.get("TMAU_PREVIEW_SECONDS")
        if delay:
            plt.show(block=False)
            plt.pause(float(delay))
            plt.close("all")
        else:
            plt.show()
