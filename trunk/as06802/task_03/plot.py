import csv
import sys
from pathlib import Path
import matplotlib.pyplot as plt

X_TIME_LABEL = "Время t, с"
CONTROL_LABEL = "Управление u(t)"
def load_csv(csv_file: Path):
    with csv_file.open("r", encoding="utf-8") as handle:
        records = list(csv.DictReader(handle))
    t = [float(r["t"]) for r in records]
    w = [float(r["w"]) for r in records]
    y = [float(r["y"]) for r in records]
    e = [float(r["e"]) for r in records]
    u = [float(r["u"]) for r in records]
    return t, w, y, e, u

def render_interactive_plot(csv_file: Path, out_img: Path):
    t, w, y, e, u = load_csv(csv_file)
    fig, ax = plt.subplots(figsize=(10, 6))

    ax.plot(t, w, "--", label="Уставка w(t)", color="black", linewidth=1.8)
    ax.plot(t, y, label="Выход объекта y(t)", color="#2980b9", linewidth=2.4)
    ax.plot(t, e, label="Ошибка e(t) = w(t) - y(t)", color="#e74c3c", linewidth=2.2)
    ax.plot(t, u, label=CONTROL_LABEL, color="#27ae60", linewidth=2.0)

    ax.axhline(0.0, color="gray", linestyle=":", linewidth=1.0)
    ax.set_title("Переходный процесс, ошибка регулирования и управление САУ (Вариант 17)")
    ax.set_xlabel(X_TIME_LABEL)
    ax.set_ylabel("Значение величин w(t), y(t), e(t), u(t)")
    ax.grid(True)
    ax.legend()

    fig.tight_layout()
    fig.savefig(out_img, dpi=150)
    plt.show()
    plt.close(fig)

def render_tuning_plot(data_dir: Path, img_dir: Path):
    curves = [
        ("stage_p.csv", "П-регулятор (Kp=1.2, Ki=0, Kd=0)", "#d35400"),
        ("stage_pi.csv", "ПИ-регулятор (Kp=1.2, Ki=0.35, Kd=0)", "#2980b9"),
        ("stage_pid.csv", "ПИД-регулятор (Kp=1.5, Ki=0.45, Kd=0.25)", "#27ae60"),
    ]
    fig, (top_ax, bot_ax) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    for fname, title, clr in curves:
        t, w, y, _, u = load_csv(data_dir / fname)
        top_ax.plot(t, y, label=title, color=clr, linewidth=2)
        bot_ax.plot(t, u, label=title, color=clr, linewidth=1.6)
    top_ax.plot(t, w, "--", color="black", label="Уставка w = 60 °C")
    top_ax.set_title("Этапы настройки ПИД-регулятора на объекте 1.7 (Вариант 17)")
    top_ax.set_ylabel("Температура y(t), °C")
    top_ax.grid(True)
    top_ax.legend()

    bot_ax.set_xlabel(X_TIME_LABEL)
    bot_ax.set_ylabel(CONTROL_LABEL)
    bot_ax.grid(True)
    bot_ax.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "tuning_var17.png", dpi=150)
    plt.close(fig)

def render_setpoints_plot(data_dir: Path, img_dir: Path):
    targets = [
        ("temp_40.csv", "w = 40 °C", "#16a085"),
        ("temp_65.csv", "w = 65 °C", "#2980b9"),
        ("temp_90.csv", "w = 90 °C", "#c0392b"),
    ]
    fig, (top_ax, bot_ax) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    for fname, title, clr in targets:
        t, w, y, _, u = load_csv(data_dir / fname)
        top_ax.plot(t, y, label=f"Выход y(t) ({title})", color=clr, linewidth=2)
        top_ax.plot(t, w, ":", color=clr, linewidth=1.2)
        bot_ax.plot(t, u, label=f"Сигнал u(t) ({title})", color=clr, linewidth=1.6)

    top_ax.set_title("Переходные процессы при разных заданных температурах (ПИД, Модель 1.7)")
    top_ax.set_ylabel("Температура y(t), °C")
    top_ax.grid(True)
    top_ax.legend()

    bot_ax.set_xlabel(X_TIME_LABEL)
    bot_ax.set_ylabel(CONTROL_LABEL)
    bot_ax.grid(True)
    bot_ax.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "setpoints_var17.png", dpi=150)
    plt.close(fig)

def render_nonlinear_and_euler_plot(data_dir: Path, img_dir: Path):
    fig, (left_ax, right_ax) = plt.subplots(1, 2, figsize=(12, 5))

    t1, w1, y1, _, _ = load_csv(data_dir / "model21_mode_b.csv")
    left_ax.plot(t1, y1, label="Выход y(t)", color="#2980b9", linewidth=2)
    left_ax.plot(t1, w1, "--", label="Уставка w = 45", color="black")
    left_ax.set_title(f"Модель 2.1 (Режим Б: останов на t={t1[-1]:.0f} с, |e|<=0.05)")
    left_ax.set_xlabel(X_TIME_LABEL)
    left_ax.set_ylabel("y(t)")
    left_ax.grid(True)
    left_ax.legend()

    t2, w2, y2, _, _ = load_csv(data_dir / "model35_pid.csv")
    right_ax.plot(t2, y2, label="Выход y(t)", color="#8e44ad", linewidth=2)
    right_ax.plot(t2, w2, "--", label="Уставка w = 35", color="black")
    right_ax.set_title("Дифференциальная модель 3.5 с ПИД-регулятором")
    right_ax.set_xlabel(X_TIME_LABEL)
    right_ax.set_ylabel("y(t)")
    right_ax.grid(True)
    right_ax.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "models_21_35.png", dpi=150)
    plt.close(fig)

def main():
    root = Path(__file__).resolve().parent
    img_dir = root / "doc" / "img"
    img_dir.mkdir(parents=True, exist_ok=True)

    if len(sys.argv) > 1:
        render_interactive_plot(Path(sys.argv[1]), img_dir / "interactive_var17.png")
        return

    data_dir = root / "data"
    render_tuning_plot(data_dir, img_dir)
    render_setpoints_plot(data_dir, img_dir)
    render_nonlinear_and_euler_plot(data_dir, img_dir)
    print("Графики Варианта 17 успешно сохранены в doc/img/.")

if __name__ == "__main__":
    main()
