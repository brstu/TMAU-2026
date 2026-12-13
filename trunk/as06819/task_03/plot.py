import csv
import sys
from pathlib import Path
import matplotlib.pyplot as plt

TIME_AXIS_LABEL = "Время t, с"
CONTROL_AXIS_LABEL = "Управление u(t)"

def read_trace(csv_path: Path):
    with csv_path.open("r", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    t = [float(r["t"]) for r in rows]
    w = [float(r["w"]) for r in rows]
    y = [float(r["y"]) for r in rows]
    e = [float(r["e"]) for r in rows]
    u = [float(r["u"]) for r in rows]
    return t, w, y, e, u

def plot_interactive_run(csv_path: Path, out_img: Path):
    t, w, y, e, u = read_trace(csv_path)
    fig, ax = plt.subplots(figsize=(10, 6))

    ax.plot(t, w, "--", label="Уставка w(t)", color="black", linewidth=1.8)
    ax.plot(t, y, label="Выход объекта y(t)", color="#2980b9", linewidth=2.4)
    ax.plot(t, e, label="Ошибка e(t) = w(t) - y(t)", color="#e74c3c", linewidth=2.2)
    ax.plot(t, u, label=CONTROL_AXIS_LABEL, color="#27ae60", linewidth=2.0)

    ax.axhline(0.0, color="gray", linestyle=":", linewidth=1.0)
    ax.set_title("Переходный процесс, ошибка регулирования и управление САУ")
    ax.set_xlabel(TIME_AXIS_LABEL)
    ax.set_ylabel("Значение величин w(t), y(t), e(t), u(t)")
    ax.grid(True)
    ax.legend()

    fig.tight_layout()
    fig.savefig(out_img, dpi=150)
    plt.show()
    plt.close(fig)

def plot_tuning_stages(data_dir: Path, img_dir: Path):
    stages = [
        ("tune_p.csv", "П-регулятор (Kp=1.2, Ki=0, Kd=0)", "#e67e22"),
        ("tune_pi.csv", "ПИ-регулятор (Kp=1.2, Ki=0.35, Kd=0)", "#2980b9"),
        ("tune_pid.csv", "ПИД-регулятор (Kp=1.5, Ki=0.45, Kd=0.25)", "#27ae60"),
    ]
    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    for fname, label, color in stages:
        t, w, y, _, u = read_trace(data_dir / fname)
        ax1.plot(t, y, label=label, color=color, linewidth=2)
        ax2.plot(t, u, label=label, color=color, linewidth=1.6)
    ax1.plot(t, w, "--", color="black", label="Уставка w = 60 °C")
    ax1.set_title("Этапы настройки регулятора на объекте 3.8 (Вариант 20)")
    ax1.set_ylabel("Температура y(t), °C")
    ax1.grid(True)
    ax1.legend()

    ax2.set_xlabel(TIME_AXIS_LABEL)
    ax2.set_ylabel(CONTROL_AXIS_LABEL)
    ax2.grid(True)
    ax2.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "tuning_stages.png", dpi=150)
    plt.close(fig)

def plot_different_setpoints(data_dir: Path, img_dir: Path):
    cases = [
        ("setpoint_45.csv", "w = 45 °C", "#16a085"),
        ("setpoint_65.csv", "w = 65 °C", "#2980b9"),
        ("setpoint_85.csv", "w = 85 °C", "#c0392b"),
    ]
    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    for fname, label, color in cases:
        t, w, y, _, u = read_trace(data_dir / fname)
        ax1.plot(t, y, label=f"Выход y(t) ({label})", color=color, linewidth=2)
        ax1.plot(t, w, ":", color=color, linewidth=1.2)
        ax2.plot(t, u, label=f"Сигнал u(t) ({label})", color=color, linewidth=1.6)

    ax1.set_title("Переходные процессы при разных заданных температурах (ПИД, Модель 3.8)")
    ax1.set_ylabel("Температура y(t), °C")
    ax1.grid(True)
    ax1.legend()

    ax2.set_xlabel(TIME_AXIS_LABEL)
    ax2.set_ylabel(CONTROL_AXIS_LABEL)
    ax2.grid(True)
    ax2.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "setpoints_comparison.png", dpi=150)
    plt.close(fig)

def plot_plant_comparison(data_dir: Path, img_dir: Path):
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))

    t1, w1, y1, _, _ = read_trace(data_dir / "model110_mode_b.csv")
    ax1.plot(t1, y1, label="Выход y(t)", color="#2980b9", linewidth=2)
    ax1.plot(t1, w1, "--", label="Уставка w = 50", color="black")
    ax1.set_title(f"Модель 1.10 (Режим Б: останов на t={t1[-1]:.0f} с, |e|<=0.05)")
    ax1.set_xlabel(TIME_AXIS_LABEL)
    ax1.set_ylabel("y(t)")
    ax1.grid(True)
    ax1.legend()

    t2, w2, y2, _, _ = read_trace(data_dir / "model24_pid.csv")
    ax2.plot(t2, y2, label="Выход y(t)", color="#8e44ad", linewidth=2)
    ax2.plot(t2, w2, "--", label="Уставка w = 35", color="black")
    ax2.set_title("Нелинейная модель 2.4 с ПИД-регулятором")
    ax2.set_xlabel(TIME_AXIS_LABEL)
    ax2.set_ylabel("y(t)")
    ax2.grid(True)
    ax2.legend()

    fig.tight_layout()
    fig.savefig(img_dir / "models_110_24.png", dpi=150)
    plt.close(fig)

def main():
    root = Path(__file__).resolve().parent
    img_dir = root / "doc" / "img"
    img_dir.mkdir(parents=True, exist_ok=True)

    if len(sys.argv) > 1:
        plot_interactive_run(Path(sys.argv[1]), img_dir / "interactive_run.png")
        return

    data_dir = root / "data"
    plot_tuning_stages(data_dir, img_dir)
    plot_different_setpoints(data_dir, img_dir)
    plot_plant_comparison(data_dir, img_dir)
    print("Графики успешно сохранены в doc/img/.")

if __name__ == "__main__":
    main()
