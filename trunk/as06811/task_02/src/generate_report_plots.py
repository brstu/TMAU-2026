import math
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
from matplotlib.ticker import MaxNLocator


def run_m110(a1, b1, b2, sig_fn, steps):
    y = 0.0
    u1 = 0.0
    u2 = 0.0
    us, ys = [], []
    for tau in range(steps):
        u = sig_fn(tau)
        y = a1 * y + b1 * u + b2 * u2
        u2 = u1
        u1 = u
        us.append(u)
        ys.append(y)
    return us, ys


def run_m22(a, b, u_min, u_max, sig_fn, steps):
    y = 0.0
    us, ys = [], []
    for tau in range(steps):
        u = sig_fn(tau)
        u_sat = min(max(u, u_min), u_max)
        y = a * y + b * u_sat
        us.append(u)
        ys.append(y)
    return us, ys


def run_m34(a, dt, y0, sig_fn, steps):
    y = y0
    us, ys = [], []
    for tau in range(steps):
        u = sig_fn(tau)
        y = y - dt * a * y * y
        us.append(u)
        ys.append(y)
    return us, ys


def save_pair(doc_dir, fname, title, us, ys, is_harm=False):
    steps = np.arange(1, len(ys) + 1)
    fig, (top, bottom) = plt.subplots(2, 1, figsize=(9.2, 6.0), sharex=True)

    if is_harm:
        t = np.linspace(0, len(ys) - 1, 400)
        top.plot(t + 1, np.sin(t), "--", color="#6366f1", alpha=0.55, linewidth=1.2)
        top.plot(steps, us, "o", color="#4f46e5", markersize=4.5)
    else:
        top.plot(steps, us, marker="o", color="#4f46e5", linewidth=1.8)
    top.set_title(title, fontsize=11.5, fontweight="bold")
    top.set_ylabel("Вход u(tau)")
    top.grid(True, linestyle="--", alpha=0.45)

    bottom.plot(steps, ys, marker="o", color="#be123c", linewidth=1.9, markersize=4.5)
    bottom.set_xlabel("Номер шага")
    bottom.set_ylabel("Выход y(tau+1)")
    bottom.grid(True, linestyle="--", alpha=0.45)
    bottom.xaxis.set_major_locator(MaxNLocator(integer=True))

    fig.tight_layout()
    fig.savefig(doc_dir / fname, dpi=150, bbox_inches="tight")
    plt.close(fig)


def save_z_plane(doc_dir):
    fig, ax = plt.subplots(figsize=(6.8, 6.8))
    ang = np.linspace(0, 2 * np.pi, 400)
    ax.plot(np.cos(ang), np.sin(ang), "--", color="#dc2626", lw=1.8, label="Единичная окружность |z| = 1")
    ax.fill(np.cos(ang), np.sin(ang), color="#4f46e5", alpha=0.06)
    ax.axhline(0, color="#94a3b8", lw=0.9)
    ax.axvline(0, color="#94a3b8", lw=0.9)

    ax.scatter([0.6], [0.0], s=110, color="#059669", zorder=5, label="Модель 1.10 (устойчивая: z = a1 = 0.6)")
    ax.scatter([-1.0], [0.0], s=105, marker="D", color="#d97706", zorder=5, label="Модель 1.1 (граница: z = -1.0)")
    ax.scatter([1.2], [0.0], s=120, marker="X", color="#dc2626", zorder=6, label="Модель 1.10 (неустойчивая: z = 1.2)")

    ax.annotate("z=0.6", xy=(0.6, 0.0), xytext=(0.45, 0.25), color="#059669", fontsize=9,
                arrowprops={"arrowstyle": "->", "color": "#059669"})
    ax.annotate("z=-1.0 (|z|=1)", xy=(-1.0, 0.0), xytext=(-1.35, 0.28), color="#b45309", fontsize=9,
                arrowprops={"arrowstyle": "->", "color": "#d97706"})
    ax.annotate("z=1.2 (>1)", xy=(1.2, 0.0), xytext=(1.02, -0.32), color="#dc2626", fontsize=9, fontweight="bold",
                arrowprops={"arrowstyle": "->", "color": "#dc2626"})

    ax.set_xlim(-1.45, 1.45)
    ax.set_ylim(-1.30, 1.30)
    ax.set_aspect("equal", adjustable="box")
    ax.set_title("Полюса линейных моделей варианта 10 на Z-плоскости", fontweight="bold")
    ax.set_xlabel("Re(z)")
    ax.set_ylabel("Im(z)")
    ax.grid(True, linestyle=":", alpha=0.6)
    ax.legend(loc="upper center", bbox_to_anchor=(0.5, -0.10), ncol=1, fontsize=8.8)

    fig.tight_layout()
    fig.savefig(doc_dir / "z_plane_variant10.png", dpi=150, bbox_inches="tight")
    plt.close(fig)


def save_euler_comparison(doc_dir):
    steps = np.arange(1, 21)
    _, y_euler = run_m34(1.0, 0.1, 1.0, lambda _: 1.0, 20)
    t_vals = steps * 0.1
    y_exact = 1.0 / (1.0 + t_vals)

    fig, ax = plt.subplots(figsize=(8.6, 4.4))
    ax.plot(t_vals, y_exact, "-", color="#4f46e5", lw=2.0, label="Точное решение y(t) = 1 / (1 + t)")
    ax.plot(t_vals, y_euler, "o--", color="#be123c", markersize=4.5, lw=1.5, label="Метод Эйлера (dt = 0.1)")
    ax.set_title("Модель 3.4: сравнение явного метода Эйлера с аналитическим решением", fontweight="bold")
    ax.set_xlabel("Время t")
    ax.set_ylabel("y(t)")
    ax.grid(True, linestyle="--", alpha=0.45)
    ax.legend(loc="upper right")

    fig.tight_layout()
    fig.savefig(doc_dir / "euler_vs_exact_3_4.png", dpi=150, bbox_inches="tight")
    plt.close(fig)


def main():
    doc_dir = (Path(__file__).resolve().parent.parent / "doc").resolve()
    doc_dir.mkdir(exist_ok=True)

    sigs = [
        ("Step", "ступенчатое воздействие", lambda _: 1.0, False),
        ("Impulse", "импульсное воздействие", lambda t: 1.0 if t == 0 else 0.0, False),
        ("Harmonic", "гармоническое воздействие", lambda t: math.sin(float(t)), True),
    ]

    for key, label, fn, is_harm in sigs:
        u, y = run_m110(0.6, 1.0, 0.5, fn, 20)
        save_pair(doc_dir, f"Model_1.10_{key}.png", f"Модель 1.10 (a1=0.6, b1=1.0, b2=0.5) — {label}", u, y, is_harm)

        u, y = run_m22(0.5, 2.0, -0.5, 0.8, fn, 20)
        save_pair(doc_dir, f"Model_2.2_{key}.png", f"Модель 2.2 (a=0.5, b=2.0, [-0.5; 0.8]) — {label}", u, y, is_harm)

        u, y = run_m34(1.0, 0.1, 1.0, fn, 20)
        save_pair(doc_dir, f"Model_3.4_{key}.png", f"Модель 3.4 (a=1.0, dt=0.1, y0=1.0) — {label}", u, y, is_harm)

    save_z_plane(doc_dir)
    save_euler_comparison(doc_dir)
    print(f"Графики варианта 10 сохранены в {doc_dir}")


if __name__ == "__main__":
    main()
