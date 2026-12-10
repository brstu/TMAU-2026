import math
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


def run_pid(plant_step, kp, ki, kd, dt, setpoint_fn, steps=60, tol=None, umin=-250.0, umax=250.0, anti_windup=True):
    u_prev = 0.0
    e1 = 0.0
    e2 = 0.0
    y = 0.0
    times, ws, ys, us, es = [], [], [], [], []
    streak = 0
    for k in range(steps):
        w = setpoint_fn(k)
        e = w - y
        dp = kp * (e - e1)
        di = ki * e * dt
        dd = (kd / dt) * (e - 2.0 * e1 + e2)
        u_raw = u_prev + dp + di + dd
        if anti_windup and ((u_raw > umax and e > 0.0) or (u_raw < umin and e < 0.0)):
            u_raw = u_prev + dp + dd
        u = max(umin, min(umax, u_raw))
        y_next = plant_step(u)
        times.append(k * dt)
        ws.append(w)
        ys.append(y_next)
        us.append(u)
        es.append(w - y_next)
        e2 = e1
        e1 = e
        u_prev = u
        y = y_next
        if tol is not None:
            if abs(w - y_next) <= tol:
                streak += 1
                if streak >= 3:
                    break
            else:
                streak = 0
    return np.array(times), np.array(ws), np.array(ys), np.array(us), np.array(es)


def make_ode33(a=1.0, b=1.0, dt=0.1):
    state = [0.0]

    def step(u):
        state[0] = state[0] + dt * (-a * state[0] + b * u)
        return state[0]

    return step


def make_linear19(a1=0.5, a2=0.2, a3=0.1, b1=1.0):
    hist = [0.0, 0.0, 0.0]

    def step(u):
        y_next = a1 * hist[-1] + a2 * hist[-2] + a3 * hist[-3] + b1 * u
        hist.append(y_next)
        return y_next

    return step


def make_nonlinear21(a=0.5, b=0.002, c=1.0, d=0.2):
    state = [0.0, 0.0, 0.0]

    def step(u):
        y_next = a * state[0] - b * (state[1] ** 2) + c * u + d * math.sin(state[2])
        state[1] = state[0]
        state[0] = y_next
        state[2] = u
        return y_next

    return step


def run_open_loop(plant_step, u_const, steps, dt):
    ys = []
    times = []
    for k in range(steps):
        times.append(k * dt)
        ys.append(plant_step(u_const))
    return np.array(times), np.array(ys)


def save_tuning_comparison(doc_dir: Path):
    dt = 0.1
    steps = 45
    t_open, y_open = run_open_loop(make_ode33(1.0, 1.0, dt), 50.0, steps, dt)
    t_p, _, y_p, u_p, _ = run_pid(make_ode33(1.0, 1.0, dt), 3.0, 0.0, 0.0, dt, lambda _: 50.0, steps)
    t_pi, _, y_pi, u_pi, _ = run_pid(make_ode33(1.0, 1.0, dt), 3.0, 5.0, 0.0, dt, lambda _: 50.0, steps)
    t_pid, _, y_pid, u_pid, _ = run_pid(make_ode33(1.0, 1.0, dt), 4.2, 6.5, 0.35, dt, lambda _: 50.0, steps)

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10.0, 7.0), sharex=True)
    ax1.axhline(50.0, linestyle="--", color="#64748b", linewidth=1.3, label="Уставка w = 50")
    ax1.plot(t_open, y_open, color="#16a34a", linewidth=1.8, linestyle=":", label="Без регулятора (открытый контур)")
    ax1.plot(t_p, y_p, color="#d97706", linewidth=1.8, label="П (Kp=3.0)")
    ax1.plot(t_pi, y_pi, color="#7c3aed", linewidth=1.8, label="ПИ (Kp=3.0, Ki=5.0)")
    ax1.plot(t_pid, y_pid, color="#0284c7", linewidth=2.3, label="ПИД (Kp=4.2, Ki=6.5, Kd=0.35)")
    ax1.set_title("Сравнение П-, ПИ- и ПИД-регулирования (Модель 3.3, w = 50 °C)", fontsize=12, fontweight="bold")
    ax1.set_ylabel("Температура y(t), °C")
    ax1.grid(True, linestyle=":", alpha=0.6)
    ax1.legend(loc="lower right", fontsize=9)

    ax2.plot(t_p, u_p, color="#d97706", linewidth=1.5, label="u(t) П")
    ax2.plot(t_pi, u_pi, color="#7c3aed", linewidth=1.5, label="u(t) ПИ")
    ax2.plot(t_pid, u_pid, color="#dc2626", linewidth=2.0, label="u(t) ПИД")
    ax2.set_xlabel("Время t, с")
    ax2.set_ylabel("Управляющий сигнал u(t)")
    ax2.grid(True, linestyle=":", alpha=0.6)
    ax2.legend(loc="upper right", fontsize=9)

    fig.tight_layout()
    fig.savefig(doc_dir / "pid_tuning_ode33.png", dpi=150, bbox_inches="tight")
    plt.close(fig)


def save_setpoints_plot(doc_dir: Path):
    dt = 0.1
    steps = 90

    def multi_sp(k):
        if k < 30:
            return 25.0
        if k < 60:
            return 80.0
        return 50.0

    t_25, _, y_25, _, _ = run_pid(make_ode33(1.0, 1.0, dt), 4.2, 6.5, 0.35, dt, lambda _: 25.0, 45)
    t_50, _, y_50, _, _ = run_pid(make_ode33(1.0, 1.0, dt), 4.2, 6.5, 0.35, dt, lambda _: 50.0, 45)
    t_80, _, y_80, _, _ = run_pid(make_ode33(1.0, 1.0, dt), 4.2, 6.5, 0.35, dt, lambda _: 80.0, 45)
    t_m, w_m, y_m, u_m, _ = run_pid(make_ode33(1.0, 1.0, dt), 4.2, 6.5, 0.35, dt, multi_sp, steps)

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11.5, 4.8))
    ax1.plot(t_25, y_25, color="#0f766e", linewidth=2.0, label="w = 25 °C")
    ax1.plot(t_50, y_50, color="#0284c7", linewidth=2.0, label="w = 50 °C")
    ax1.plot(t_80, y_80, color="#dc2626", linewidth=2.0, label="w = 80 °C")
    ax1.set_title("Разгон до разных температур (Модель 3.3)", fontsize=11, fontweight="bold")
    ax1.set_xlabel("Время t, с")
    ax1.set_ylabel("Температура y(t), °C")
    ax1.grid(True, linestyle=":", alpha=0.6)
    ax1.legend(loc="lower right")

    ax2.step(t_m, w_m, where="post", linestyle="--", color="#475569", linewidth=1.5, label="Уставка w(t)")
    ax2.plot(t_m, y_m, color="#0284c7", linewidth=2.1, label="Выход y(t)")
    ax2.plot(t_m, u_m, color="#dc2626", linewidth=1.4, alpha=0.75, label="Управление u(t)")
    ax2.set_title("Ступенчатое изменение уставки (25 -> 80 -> 50 °C)", fontsize=11, fontweight="bold")
    ax2.set_xlabel("Время t, с")
    ax2.set_ylabel("Значение")
    ax2.grid(True, linestyle=":", alpha=0.6)
    ax2.legend(loc="upper right", fontsize=8.5)

    fig.tight_layout()
    fig.savefig(doc_dir / "pid_setpoints_ode33.png", dpi=150, bbox_inches="tight")
    plt.close(fig)


def save_models_comparison(doc_dir: Path):
    t19, w19, y19, u19, _ = run_pid(make_linear19(0.5, 0.2, 0.1, 1.0), 0.30, 0.18, 0.08, 1.0, lambda _: 50.0, 40)
    t21, w21, y21, u21, _ = run_pid(make_nonlinear21(0.5, 0.002, 1.0, 0.2), 0.48, 0.35, 0.05, 1.0, lambda _: 50.0, 40)
    t33, w33, y33, u33, _ = run_pid(make_ode33(1.0, 1.0, 0.1), 4.2, 6.5, 0.35, 0.1, lambda _: 50.0, 40)

    fig, axes = plt.subplots(1, 3, figsize=(13.2, 4.4))
    configs = [
        (axes[0], t33, w33, y33, u33, "Модель 3.3 (ОДУ Эйлера)", "Время t, с"),
        (axes[1], t19, w19, y19, u19, "Модель 1.9 (Линейная)", "Такт tau"),
        (axes[2], t21, w21, y21, u21, "Модель 2.1 (Нелинейная)", "Такт tau"),
    ]
    for ax, t, w, y, u, title, xlabel in configs:
        ax.plot(t, w, "--", color="#64748b", linewidth=1.3, label="w")
        ax.plot(t, y, color="#0284c7", linewidth=2.0, label="y(t)")
        ax.plot(t, u, color="#dc2626", linewidth=1.4, alpha=0.8, label="u(t)")
        ax.set_title(title, fontsize=10.5, fontweight="bold")
        ax.set_xlabel(xlabel)
        ax.grid(True, linestyle=":", alpha=0.6)
        ax.legend(loc="best", fontsize=8.5)

    axes[0].set_ylabel("Значение")
    fig.tight_layout()
    fig.savefig(doc_dir / "pid_models_comparison.png", dpi=150, bbox_inches="tight")
    plt.close(fig)


def save_mode_b_tolerance_plot(doc_dir: Path):
    dt = 0.1
    eps = 0.05
    t_b, w_b, y_b, _, e_b = run_pid(make_ode33(1.0, 1.0, dt), 4.2, 6.5, 0.35, dt, lambda _: 50.0, steps=200, tol=eps)

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(9.8, 6.2), sharex=True)
    ax1.plot(t_b, w_b, "--", color="#475569", linewidth=1.3, label="Уставка w = 50 °C")
    ax1.fill_between(t_b, 50.0 - eps, 50.0 + eps, color="#10b981", alpha=0.22, label=f"Коридор ±{eps}")
    ax1.plot(t_b, y_b, color="#0284c7", linewidth=2.1, marker="o", markersize=3.5, label="Выход y(t)")
    ax1.set_title(f"Режим Б: остановка при |e| <= {eps} (выполнено {len(t_b)} шагов)", fontsize=11.5, fontweight="bold")
    ax1.set_ylabel("Температура y(t), °C")
    ax1.grid(True, linestyle=":", alpha=0.6)
    ax1.legend(loc="lower right")

    ax2.plot(t_b, np.abs(e_b), color="#d97706", linewidth=1.9, label="|e(t)|")
    ax2.axhline(eps, linestyle="--", color="#10b981", linewidth=1.4, label=f"Порог eps = {eps}")
    ax2.set_yscale("log")
    ax2.set_xlabel("Время t, с")
    ax2.set_ylabel("Модуль ошибки |e(t)|")
    ax2.grid(True, linestyle=":", alpha=0.6)
    ax2.legend(loc="upper right")

    fig.tight_layout()
    fig.savefig(doc_dir / "pid_mode_b_tolerance.png", dpi=150, bbox_inches="tight")
    plt.close(fig)


def main():
    script_dir = Path(__file__).resolve().parent
    doc_dir = (script_dir.parent / "doc" / "img").resolve()
    doc_dir.mkdir(parents=True, exist_ok=True)

    save_tuning_comparison(doc_dir)
    save_setpoints_plot(doc_dir)
    save_models_comparison(doc_dir)
    save_mode_b_tolerance_plot(doc_dir)
    print(f"Графики ПР №3 сохранены в {doc_dir}")


if __name__ == "__main__":
    main()
