import csv
from pathlib import Path
import matplotlib.pyplot as plt

AXIS_TIME_TITLE = "Время t, с"


def read_series(csv_path: Path):
    with csv_path.open("r", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))
    t = [float(r["t"]) for r in rows]
    w = [float(r["w"]) for r in rows]
    y = [float(r["y"]) for r in rows]
    u = [float(r["u"]) for r in rows]
    return t, w, y, u


def build_tuning_figure(data_dir: Path, img_dir: Path):
    items = [
        ("var16_p.csv", "П-регулятор (Kp=1.2, Ki=0, Kd=0)", "#e67e22"),
        ("var16_pi.csv", "ПИ-регулятор (Kp=1.2, Ki=0.35, Kd=0)", "#2980b9"),
        ("var16_pid.csv", "ПИД-регулятор (Kp=1.5, Ki=0.45, Kd=0.25)", "#27ae60"),
    ]
    fig, (ax_top, ax_bot) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    for fname, caption, clr in items:
        t, w, y, u = read_series(data_dir / fname)
        ax_top.plot(t, y, label=caption, color=clr, linewidth=2)
        ax_bot.plot(t, u, label=caption, color=clr, linewidth=1.6)
    ax_top.plot(t, w, "--", color="black", label="Уставка w = 60 °C")
    ax_top.set_title("Этапы настройки ПИД-регулятора на объекте 1.6 (Вариант 16)")
    ax_top.set_ylabel("Температура y(t), °C")
    ax_top.grid(True)
    ax_top.legend()

    ax_bot.set_xlabel(AXIS_TIME_TITLE)
    ax_bot.set_ylabel("Управление u(t)")
    ax_bot.grid(True)
    ax_bot.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "tuning_var16.png", dpi=150)
    plt.close(fig)


def build_setpoints_figure(data_dir: Path, img_dir: Path):
    levels = [
        ("var16_temp_40.csv", "w = 40 °C", "#16a085"),
        ("var16_temp_65.csv", "w = 65 °C", "#2980b9"),
        ("var16_temp_90.csv", "w = 90 °C", "#c0392b"),
    ]
    fig, (ax_top, ax_bot) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    for fname, caption, clr in levels:
        t, w, y, u = read_series(data_dir / fname)
        ax_top.plot(t, y, label=f"Выход y(t) ({caption})", color=clr, linewidth=2)
        ax_top.plot(t, w, ":", color=clr, linewidth=1.2)
        ax_bot.plot(t, u, label=f"Сигнал u(t) ({caption})", color=clr, linewidth=1.6)

    ax_top.set_title("Переходные процессы при разных заданных температурах (ПИД, Модель 1.6)")
    ax_top.set_ylabel("Температура y(t), °C")
    ax_top.grid(True)
    ax_top.legend()

    ax_bot.set_xlabel(AXIS_TIME_TITLE)
    ax_bot.set_ylabel("Управление u(t)")
    ax_bot.grid(True)
    ax_bot.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "setpoints_var16.png", dpi=150)
    plt.close(fig)


def build_nonlinear_and_euler_figure(data_dir: Path, img_dir: Path):
    fig, (ax_left, ax_right) = plt.subplots(1, 2, figsize=(12, 5))

    t1, w1, y1, _ = read_series(data_dir / "model210_mode_b.csv")
    ax_left.plot(t1, y1, label="Выход y(t)", color="#2980b9", linewidth=2)
    ax_left.plot(t1, w1, "--", label="Уставка w = 35", color="black")
    ax_left.set_title(f"Модель 2.10 (Режим Б: останов на t={t1[-1]:.0f} с, |e|<=0.05)")
    ax_left.set_xlabel(AXIS_TIME_TITLE)
    ax_left.set_ylabel("y(t)")
    ax_left.grid(True)
    ax_left.legend()

    t2, w2, y2, _ = read_series(data_dir / "model34_pid.csv")
    ax_right.plot(t2, y2, label="Выход y(t)", color="#8e44ad", linewidth=2)
    ax_right.plot(t2, w2, "--", label="Уставка w = 45", color="black")
    ax_right.set_title("Дифференциальная модель 3.4 с ПИД-регулятором")
    ax_right.set_xlabel(AXIS_TIME_TITLE)
    ax_right.set_ylabel("y(t)")
    ax_right.grid(True)
    ax_right.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "models_210_34.png", dpi=150)
    plt.close(fig)


def main():
    root = Path(__file__).resolve().parent
    data_dir = root / "data"
    img_dir = root / "doc" / "img"
    img_dir.mkdir(parents=True, exist_ok=True)

    build_tuning_figure(data_dir, img_dir)
    build_setpoints_figure(data_dir, img_dir)
    build_nonlinear_and_euler_figure(data_dir, img_dir)
    print("Графики Варианта 16 успешно сохранены в doc/img/.")


if __name__ == "__main__":
    main()