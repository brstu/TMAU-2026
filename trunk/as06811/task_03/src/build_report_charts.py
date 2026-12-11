#!/usr/bin/env python3

from __future__ import annotations

import math
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

import matplotlib.pyplot as plt

TIME_AXIS_TEXT = "Время t, с"
TEMP_AXIS_TEXT = "Регулируемая величина y(t), °C"
CTRL_AXIS_TEXT = "Управление u(t)"
SETPOINT_50_LABEL = "Уставка w = 50 °C"
LEGEND_BOTTOM_RIGHT = "lower right"
LEGEND_TOP_RIGHT = "upper right"
DOTTED_GRID_ALPHA = 0.55


@dataclass
class PidParams:
    kp: float
    ki: float
    kd: float
    dt: float = 0.1
    u_min: float = -250.0
    u_max: float = 250.0
    anti_windup: bool = True


def plant_34(a: float = 0.002, b: float = 0.2, dt: float = 0.1) -> Callable[[float], float]:
    y_curr = 0.0

    def advance(u: float) -> float:
        nonlocal y_curr
        y_curr = y_curr + dt * (-a * (y_curr ** 2) + b * u)
        return y_curr

    return advance


def plant_110(a1: float = 0.6, b1: float = 1.0, b2: float = 0.5) -> Callable[[float], float]:
    y_curr = 0.0
    u_d1 = 0.0
    u_d2 = 0.0

    def advance(u: float) -> float:
        nonlocal y_curr, u_d1, u_d2
        y_curr = a1 * y_curr + b1 * u + b2 * u_d2
        u_d2 = u_d1
        u_d1 = u
        return y_curr

    return advance


def plant_22(a: float = 0.5, b: float = 2.0, low: float = -30.0, high: float = 30.0) -> Callable[[float], float]:
    y_curr = 0.0

    def advance(u: float) -> float:
        nonlocal y_curr
        clamped_u = max(low, min(high, u))
        y_curr = a * y_curr + b * clamped_u
        return y_curr

    return advance


def run_loop(
    step_plant: Callable[[float], float],
    pid: PidParams,
    setpoints: list[float],
    eps: float | None = None,
    hold: int = 3,
) -> tuple[list[float], list[float], list[float], list[float]]:
    times: list[float] = []
    targets: list[float] = []
    outputs: list[float] = []
    controls: list[float] = []

    u_prev = 0.0
    e_p1 = 0.0
    e_p2 = 0.0
    y_curr = 0.0
    streak = 0

    for idx, target in enumerate(setpoints):
        err = target - y_curr
        dp = pid.kp * (err - e_p1)
        di = pid.ki * err * pid.dt
        dd = (pid.kd / pid.dt) * (err - 2.0 * e_p1 + e_p2)

        u_cand = u_prev + dp + di + dd
        if pid.anti_windup and ((u_cand > pid.u_max and err > 0.0) or (u_cand < pid.u_min and err < 0.0)):
            u_cand = u_prev + dp + dd

        u_out = max(pid.u_min, min(pid.u_max, u_cand))
        y_curr = step_plant(u_out)

        times.append(idx * pid.dt)
        targets.append(target)
        outputs.append(y_curr)
        controls.append(u_out)

        e_p2 = e_p1
        e_p1 = err
        u_prev = u_out

        if eps is not None:
            streak = streak + 1 if math.fabs(target - y_curr) <= eps else 0
            if streak >= hold:
                break

    return times, targets, outputs, controls


def configure_axis(ax: plt.Axes, xlabel: str, ylabel: str, title: str, loc: str) -> None:
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.grid(True, linestyle=":", alpha=DOTTED_GRID_ALPHA)
    ax.legend(loc=loc)


def build_chart_tuning(out_dir: Path) -> None:
    setpoints = [50.0] * 45
    presets = [
        ("П (Kp=10.0, Ki=0, Kd=0)", PidParams(10.0, 0.0, 0.0), "#94a3b8", ":"),
        ("ПИ (Kp=10.0, Ki=12.0, Kd=0)", PidParams(10.0, 12.0, 0.0), "#f59e0b", "-."),
        ("ПИД (Kp=13.0, Ki=12.0, Kd=0.9)", PidParams(13.0, 12.0, 0.9), "#0284c7", "-"),
    ]

    fig, (ax_y, ax_u) = plt.subplots(1, 2, figsize=(12, 4.6))
    ax_y.axhline(50.0, color="#334155", linestyle="--", linewidth=1.2, label=SETPOINT_50_LABEL)

    for label, params, color, style in presets:
        t, _, y, u = run_loop(plant_34(), params, setpoints)
        ax_y.plot(t, y, linestyle=style, color=color, linewidth=2.0, label=label)
        ax_u.step(t, u, where="post", linestyle=style, color=color, linewidth=1.7, label=label)

    configure_axis(ax_y, TIME_AXIS_TEXT, TEMP_AXIS_TEXT, "Подбор П → ПИ → ПИД на Модели 3.4", LEGEND_BOTTOM_RIGHT)
    configure_axis(ax_u, TIME_AXIS_TEXT, CTRL_AXIS_TEXT, "Сигнал управления u(t)", LEGEND_TOP_RIGHT)
    fig.tight_layout()
    fig.savefig(out_dir / "chart1_v10_tuning_3_4.png", dpi=160)
    plt.close(fig)


def build_chart_setpoints(out_dir: Path) -> None:
    fig, ax = plt.subplots(figsize=(8.6, 4.6))
    pid = PidParams(13.0, 12.0, 0.9, dt=0.1)
    cases = [
        (25.0, "#10b981", "w = 25 °C"),
        (50.0, "#0284c7", "w = 50 °C"),
        (80.0, "#e11d48", "w = 80 °C"),
    ]
    for level, color, label in cases:
        t, _, y, _ = run_loop(plant_34(), pid, [level] * 250, eps=0.05, hold=3)
        ax.axhline(level, color=color, linestyle="--", alpha=0.45, linewidth=1.0)
        ax.plot(t, y, color=color, linewidth=2.0, label=f"{label} ({len(t)} тактов)")

    configure_axis(ax, TIME_AXIS_TEXT, TEMP_AXIS_TEXT, "Модель 3.4: Режим Б при уставках 25, 50 и 80 °C", LEGEND_BOTTOM_RIGHT)
    fig.tight_layout()
    fig.savefig(out_dir / "chart2_v10_setpoints_3_4.png", dpi=160)
    plt.close(fig)


def build_chart_all_models(out_dir: Path) -> None:
    fig, (ax_left, ax_right) = plt.subplots(1, 2, figsize=(12, 4.6))
    t34, _, y34, _ = run_loop(plant_34(), PidParams(13.0, 12.0, 0.9, dt=0.1), [50.0] * 200, eps=0.05)
    t110, _, y110, _ = run_loop(plant_110(), PidParams(0.24, 0.14, 0.04, dt=1.0), [50.0] * 100, eps=0.05)
    t22, _, y22, _ = run_loop(plant_22(), PidParams(0.25, 0.22, 0.02, dt=1.0), [50.0] * 100, eps=0.05)

    ax_left.axhline(50.0, color="#334155", linestyle="--", linewidth=1.1, label=SETPOINT_50_LABEL)
    ax_left.plot(t34, y34, color="#0284c7", linewidth=2.1, label=f"Модель 3.4 ({len(t34)} шаг.)")
    configure_axis(ax_left, TIME_AXIS_TEXT, TEMP_AXIS_TEXT, "Тепловая модель 3.4 (Δt = 0.1 с)", LEGEND_BOTTOM_RIGHT)

    ax_right.axhline(50.0, color="#334155", linestyle="--", linewidth=1.1, label=SETPOINT_50_LABEL)
    ax_right.plot(t110, y110, marker="o", markersize=3, color="#8b5cf6", linewidth=2.0, label=f"Модель 1.10 ({len(t110)} шаг.)")
    ax_right.plot(t22, y22, marker="s", markersize=3, color="#ea580c", linewidth=2.0, label=f"Модель 2.2 ({len(t22)} шаг.)")
    configure_axis(ax_right, TIME_AXIS_TEXT, TEMP_AXIS_TEXT, "Дискретные модели 1.10 и 2.2 (Δt = 1.0 с)", LEGEND_BOTTOM_RIGHT)

    fig.tight_layout()
    fig.savefig(out_dir / "chart3_v10_all_plants.png", dpi=160)
    plt.close(fig)


def build_chart_antiwindup(out_dir: Path) -> None:
    schedule = [25.0] * 45 + [80.0] * 45 + [45.0] * 45
    fig, (ax_y, ax_u) = plt.subplots(1, 2, figsize=(12, 4.6))

    t_aw, w_ref, y_aw, u_aw = run_loop(plant_34(), PidParams(13.0, 12.0, 0.9, dt=0.1, anti_windup=True), schedule)
    t_no, _, y_no, u_no = run_loop(plant_34(), PidParams(13.0, 12.0, 0.9, dt=0.1, anti_windup=False), schedule)

    ax_y.step(t_aw, w_ref, where="post", color="#334155", linestyle="--", linewidth=1.3, label="Каскадная уставка")
    ax_y.plot(t_no, y_no, color="#ef4444", linestyle="-.", linewidth=1.8, label="Без Anti-windup")
    ax_y.plot(t_aw, y_aw, color="#0284c7", linewidth=2.2, label="С Anti-windup")
    configure_axis(ax_y, TIME_AXIS_TEXT, TEMP_AXIS_TEXT, "Отработка каскада 25 → 80 → 45 °C", LEGEND_TOP_RIGHT)

    ax_u.step(t_no, u_no, where="post", color="#ef4444", linestyle="-.", linewidth=1.6, label="u(t) без Anti-windup")
    ax_u.step(t_aw, u_aw, where="post", color="#0284c7", linewidth=1.8, label="u(t) с Anti-windup")
    configure_axis(ax_u, TIME_AXIS_TEXT, CTRL_AXIS_TEXT, "Ограничение актуатора [-250; 250]", LEGEND_TOP_RIGHT)

    fig.tight_layout()
    fig.savefig(out_dir / "chart4_v10_cascade_schedule.png", dpi=160)
    plt.close(fig)


def main() -> int:
    img_dir = (Path(__file__).resolve().parent.parent / "doc" / "img").resolve()
    img_dir.mkdir(parents=True, exist_ok=True)
    build_chart_tuning(img_dir)
    build_chart_setpoints(img_dir)
    build_chart_all_models(img_dir)
    build_chart_antiwindup(img_dir)
    print(f"Все иллюстрации сохранены в {img_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())