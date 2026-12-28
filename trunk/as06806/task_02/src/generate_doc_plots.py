import math
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
from matplotlib.ticker import MaxNLocator


def simulate_model_19(a1, a2, a3, b1, signal_fn, steps):
    y_hist = [0.0, 0.0, 0.0]
    u_vals, y_vals = [], []
    for tau in range(steps):
        u = signal_fn(tau)
        y_next = a1 * y_hist[-1] + a2 * y_hist[-2] + a3 * y_hist[-3] + b1 * u
        y_hist.append(y_next)
        u_vals.append(u)
        y_vals.append(y_next)
    return u_vals, y_vals


def simulate_model_21(a, b, c, d, signal_fn, steps):
    y_curr, y_prev = 0.0, 0.0
    u_prev = 0.0
    u_vals, y_vals = [], []
    for tau in range(steps):
        u = signal_fn(tau)
        y_next = a * y_curr - b * (y_prev ** 2) + c * u + d * math.sin(u_prev)
        y_prev = y_curr
        y_curr = y_next
        u_prev = u
        u_vals.append(u)
        y_vals.append(y_next)
    return u_vals, y_vals


def simulate_model_33(a, b, dt, signal_fn, steps):
    y_curr = 0.0
    u_vals, y_vals = [], []
    for tau in range(steps):
        u = signal_fn(tau)
        y_next = y_curr + dt * (-a * y_curr + b * u)
        y_curr = y_next
        u_vals.append(u)
        y_vals.append(y_next)
    return u_vals, y_vals


def signal_step(tau):
    return 1.0


def signal_impulse(tau):
    return 1.0 if tau == 0 else 0.0


def signal_harmonic(tau):
    return math.sin(float(tau))


def save_response_plot(doc_dir, filename, title, steps, u_vals, y_vals, is_harmonic=False):
    x = np.arange(1, steps + 1)
    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(9.5, 6.2), sharex=True)

    if is_harmonic:
        t_fine = np.linspace(0, steps - 1, 500)
        ax1.plot(t_fine + 1, np.sin(t_fine), "--", color="#64748b", alpha=0.65, linewidth=1.2, label="sin(tau)")
        ax1.plot(x, u_vals, "o", color="#d97706", markersize=4.5, label="u(tau)")
        ax1.legend(loc="upper right", frameon=True)
    else:
        ax1.step(x, u_vals, where="mid", color="#d97706", linewidth=1.8, label="u(tau)")
        ax1.plot(x, u_vals, "o", color="#b45309", markersize=4)

    ax1.set_title(title, fontsize=12, fontweight="bold", pad=10)
    ax1.set_ylabel("Вход u(tau)")
    ax1.grid(True, linestyle=":", alpha=0.6)

    ax2.plot(x, y_vals, color="#0f766e", linewidth=2.0, marker="o", markersize=4, label="y(tau+1)")
    ax2.fill_between(x, 0, y_vals, color="#0f766e", alpha=0.08)
    ax2.set_xlabel("Шаг моделирования (tau + 1)")
    ax2.set_ylabel("Выход y(tau+1)")
    ax2.grid(True, linestyle=":", alpha=0.6)
    ax2.xaxis.set_major_locator(MaxNLocator(integer=True))
    ax2.legend(loc="best", frameon=True)

    fig.tight_layout()
    fig.savefig(doc_dir / filename, dpi=150, bbox_inches="tight")
    plt.close(fig)


def save_z_plane_plot(doc_dir):
    fig, ax = plt.subplots(figsize=(7.6, 7.6))
    theta = np.linspace(0, 2 * np.pi, 400)
    ax.plot(np.cos(theta), np.sin(theta), "--", color="#dc2626", linewidth=1.8, label="Граница устойчивости |z| = 1")
    ax.fill(np.cos(theta), np.sin(theta), color="#10b981", alpha=0.07)

    ax.axhline(0, color="#94a3b8", linewidth=0.9)
    ax.axvline(0, color="#94a3b8", linewidth=0.9)

    poles_19_stable = np.roots([1.0, -0.5, -0.2, -0.1])
    poles_19_unstable = np.roots([1.0, -1.1, -0.3, 0.1])
    pole_33 = np.array([1.0 - 1.0 * 0.2 + 0j])
    pole_11 = np.array([-0.60 + 0j])

    ax.scatter(
        poles_19_stable.real, poles_19_stable.imag,
        s=105, color="#0f766e", edgecolors="white", linewidths=0.9, zorder=5,
        label="Модель 1.9 (устойчивая: a1=0.5, a2=0.2, a3=0.1)"
    )
    ax.scatter(
        pole_33.real, pole_33.imag,
        s=105, marker="^", color="#2563eb", edgecolors="white", linewidths=0.8, zorder=6,
        label="Модель 3.3 (Эйлер: a=1.0, dt=0.2, z=0.80)"
    )
    ax.scatter(
        pole_11.real, pole_11.imag,
        s=90, marker="s", color="#d97706", edgecolors="white", linewidths=0.8, zorder=5,
        label="Модель 1.1 (устойчивая: a=-0.60)"
    )
    ax.scatter(
        poles_19_unstable.real, poles_19_unstable.imag,
        s=115, marker="X", color="#dc2626", edgecolors="white", linewidths=0.7, zorder=7,
        label="Модель 1.9 (неустойчивая: a1=1.1, a2=0.3, a3=-0.1)"
    )

    ax.annotate("z1=0.865", xy=(0.865, 0.0), xytext=(0.94, 0.25),
                fontsize=8.5, color="#0f766e",
                arrowprops={"arrowstyle": "->", "color": "#0f766e", "lw": 0.9})
    ax.annotate("z2,3=-0.182+-0.287j", xy=(-0.182, 0.287), xytext=(-0.82, 0.56),
                fontsize=8.5, color="#0f766e",
                arrowprops={"arrowstyle": "->", "color": "#0f766e", "lw": 0.9})
    ax.annotate("z=0.80 (3.3)", xy=(0.80, 0.0), xytext=(0.56, -0.32),
                fontsize=8.5, color="#2563eb",
                arrowprops={"arrowstyle": "->", "color": "#2563eb", "lw": 0.9})
    ax.annotate("z=-0.60 (1.1)", xy=(-0.60, 0.0), xytext=(-1.12, -0.34),
                fontsize=8.5, color="#b45309",
                arrowprops={"arrowstyle": "->", "color": "#d97706", "lw": 0.9})
    ax.annotate("|z|max=1.274\n(вне круга)", xy=(1.274, 0.0), xytext=(1.02, -0.45),
                fontsize=8.5, color="#dc2626", fontweight="bold",
                arrowprops={"arrowstyle": "->", "color": "#dc2626", "lw": 1.0})

    ax.set_xlim(-1.45, 1.55)
    ax.set_ylim(-1.35, 1.35)
    ax.set_aspect("equal", adjustable="box")
    ax.set_title("Распределение полюсов моделей варианта 9 на Z-плоскости", fontsize=11.5, fontweight="bold", pad=10)
    ax.set_xlabel("Re(z)")
    ax.set_ylabel("Im(z)")
    ax.grid(True, linestyle=":", alpha=0.6)
    ax.legend(loc="upper center", bbox_to_anchor=(0.5, -0.10), ncol=1, fontsize=9, frameon=True)

    fig.tight_layout()
    fig.savefig(doc_dir / "z_plane_variant9.png", dpi=150, bbox_inches="tight")
    plt.close(fig)


def save_stability_region_plot(doc_dir):
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11.2, 4.7))

    a3_vals = np.linspace(-1.1, 0.9, 480)
    radii_19 = [np.max(np.abs(np.roots([1.0, -0.5, -0.2, -a3]))) for a3 in a3_vals]
    ax1.plot(a3_vals, radii_19, color="#0f766e", linewidth=2.0, label="|z|max (a1=0.5, a2=0.2)")
    ax1.axhline(1.0, color="#dc2626", linestyle="--", linewidth=1.4, label="Граница |z| = 1")
    stable_mask_19 = np.array(radii_19) < 1.0
    ax1.fill_between(a3_vals, 0, radii_19, where=stable_mask_19, color="#10b981", alpha=0.14)
    ax1.set_ylim(0, 1.45)
    ax1.set_title("Модель 1.9: зависимость |z|max от a3", fontsize=10.5, fontweight="bold")
    ax1.set_xlabel("Коэффициент a3")
    ax1.set_ylabel("Спектральный радиус |z|max")
    ax1.grid(True, linestyle=":", alpha=0.6)
    ax1.legend(loc="upper center", fontsize=8.5)

    dt_vals = np.linspace(0.0, 2.5, 400)
    radii_33 = np.abs(1.0 - 1.0 * dt_vals)
    ax2.plot(dt_vals, radii_33, color="#2563eb", linewidth=2.0, label="|1 - a*dt| (a=1.0)")
    ax2.axhline(1.0, color="#dc2626", linestyle="--", linewidth=1.4, label="Граница |z| = 1")
    ax2.fill_between(dt_vals, 0, radii_33, where=(radii_33 < 1.0), color="#3b82f6", alpha=0.12)
    ax2.set_ylim(0, 1.6)
    ax2.set_title("Модель 3.3 (Эйлер): запас устойчивости по шагу dt", fontsize=10.5, fontweight="bold")
    ax2.set_xlabel("Шаг дискретизации dt")
    ax2.set_ylabel("|z| = |1 - a*dt|")
    ax2.grid(True, linestyle=":", alpha=0.6)
    ax2.legend(loc="upper left", fontsize=8.5)

    fig.tight_layout()
    fig.savefig(doc_dir / "stability_region_1_9.png", dpi=150, bbox_inches="tight")
    plt.close(fig)


def main():
    script_dir = Path(__file__).resolve().parent
    doc_dir = (script_dir.parent / "doc").resolve()
    doc_dir.mkdir(exist_ok=True)

    steps = 40
    signals = [
        ("Step", "ступенчатое воздействие", signal_step, False),
        ("Impulse", "импульсное воздействие", signal_impulse, False),
        ("Harmonic", "гармоническое воздействие", signal_harmonic, True),
    ]

    for sig_key, sig_label, sig_fn, is_harm in signals:
        u19, y19 = simulate_model_19(0.5, 0.2, 0.1, 1.0, sig_fn, steps)
        save_response_plot(
            doc_dir,
            f"Model_1.9_{sig_key}.png",
            f"Модель 1.9 (a1=0.5, a2=0.2, a3=0.1, b1=1.0) — {sig_label}",
            steps,
            u19,
            y19,
            is_harm,
        )

        u21, y21 = simulate_model_21(0.5, 0.1, 1.0, 0.5, sig_fn, steps)
        save_response_plot(
            doc_dir,
            f"Model_2.1_{sig_key}.png",
            f"Модель 2.1 (a=0.5, b=0.1, c=1.0, d=0.5) — {sig_label}",
            steps,
            u21,
            y21,
            is_harm,
        )

        u33, y33 = simulate_model_33(1.0, 1.0, 0.2, sig_fn, steps)
        save_response_plot(
            doc_dir,
            f"Model_3.3_{sig_key}.png",
            f"Модель 3.3 (a=1.0, b=1.0, dt=0.2) — {sig_label}",
            steps,
            u33,
            y33,
            is_harm,
        )

    save_z_plane_plot(doc_dir)
    save_stability_region_plot(doc_dir)
    print(f"Графики для отчёта сохранены в {doc_dir}")


if __name__ == "__main__":
    main()
