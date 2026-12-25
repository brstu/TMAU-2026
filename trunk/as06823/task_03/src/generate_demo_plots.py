"""Create illustrative PID response plots for the task_03 README.

This script is intentionally independent from the C++ program and its CSV output.
It simulates three plant examples with fixed, documented parameters and saves
PNG figures into ../doc/img.

Run from this directory:
    python generate_demo_plots.py

Or from the task_03 project root:
    python src/generate_demo_plots.py
"""

from __future__ import annotations

import math
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

try:
    import matplotlib.pyplot as plt
except ImportError:
    print(
        "Не найдена библиотека matplotlib. Установите её командой:\n"
        "python -m pip install matplotlib",
        file=sys.stderr,
    )
    raise SystemExit(1)


PROJECT_DIR = Path(__file__).resolve().parents[1]
IMAGE_DIR = PROJECT_DIR / "doc" / "img"


@dataclass(frozen=True)
class PIDParameters:
    """Fixed PID coefficients and output limits for one demonstration."""

    kp: float
    ki: float
    kd: float
    min_output: float
    max_output: float


@dataclass(frozen=True)
class Experiment:
    """Parameters that define one illustrative plant experiment."""

    key: str
    title: str
    setpoint: float
    dt: float
    steps: int
    pid: PIDParameters
    plant_step: Callable[[float, float, float], float]


def make_model16_step(a1: float, a2: float, a3: float, b: float):
    """Return a stateful step function for discrete model 1.6."""

    previous_y = 0.0
    previous_previous_y = 0.0

    def step(current_y: float, control: float, _dt: float) -> float:
        nonlocal previous_y, previous_previous_y
        next_y = (
            a1 * current_y
            + a2 * previous_y
            + a3 * previous_previous_y
            + b * control
        )
        previous_previous_y = previous_y
        previous_y = current_y
        return next_y

    return step


def make_model28_step(a: float, b: float, c: float):
    """Return a stateful step function for nonlinear discrete model 2.8."""

    previous_y = 0.0

    def step(current_y: float, control: float, _dt: float) -> float:
        nonlocal previous_y
        next_y = (
            a * current_y * (1.0 - current_y)
            + b * control
            + c * math.sin(previous_y * control)
        )
        previous_y = current_y
        return next_y

    return step


def make_model310_step(a: float, b: float):
    """Return one Euler integration step for continuous model 3.10."""

    def step(current_y: float, control: float, dt: float) -> float:
        derivative = -a * current_y + b + control
        return current_y + dt * derivative

    return step


class IncrementalPID:
    """Small incremental PID implementation used only for the examples."""

    def __init__(self, parameters: PIDParameters, dt: float) -> None:
        if dt <= 0.0:
            raise ValueError("Шаг моделирования dt должен быть положительным.")

        self.parameters = parameters
        self.dt = dt
        self.previous_error = 0.0
        self.previous_previous_error = 0.0
        self.previous_output = 0.0

    def calculate(self, setpoint: float, measurement: float) -> float:
        error = setpoint - measurement
        p = self.parameters

        delta_p = p.kp * (error - self.previous_error)
        delta_i = p.ki * self.dt * error
        delta_d = (p.kd / self.dt) * (
            error - 2.0 * self.previous_error + self.previous_previous_error
        )

        requested_output = self.previous_output + delta_p + delta_i + delta_d
        output = max(p.min_output, min(p.max_output, requested_output))

        self.previous_previous_error = self.previous_error
        self.previous_error = error
        self.previous_output = output
        return output


def run_experiment(experiment: Experiment) -> dict[str, list[float]]:
    """Run one fixed-duration closed-loop example and return plot data."""

    controller = IncrementalPID(experiment.pid, experiment.dt)
    times = [0.0]
    outputs = [0.0]
    controls = [0.0]

    current_y = 0.0
    for step_index in range(experiment.steps):
        control = controller.calculate(experiment.setpoint, current_y)
        next_y = experiment.plant_step(current_y, control, experiment.dt)

        if not math.isfinite(next_y):
            raise ArithmeticError(
                f"Модель {experiment.key} вернула некорректное значение."
            )

        current_y = next_y
        times.append((step_index + 1) * experiment.dt)
        outputs.append(current_y)
        controls.append(control)

    return {
        "time": times,
        "output": outputs,
        "control": controls,
    }


def save_experiment_plot(experiment: Experiment, data: dict[str, list[float]]) -> None:
    """Save process output and controller output in one two-panel figure."""

    figure, (output_axis, control_axis) = plt.subplots(
        2,
        1,
        figsize=(10, 7),
        sharex=True,
        gridspec_kw={"height_ratios": [2, 1]},
    )

    output_axis.plot(
        data["time"],
        data["output"],
        label="Выход объекта y(t)",
        linewidth=2,
    )
    output_axis.axhline(
        experiment.setpoint,
        linestyle="--",
        label=f"Заданное значение r = {experiment.setpoint:g}",
    )
    output_axis.set_title(f"{experiment.title}: пример работы PID-регулятора")
    output_axis.set_ylabel("Выход объекта")
    output_axis.grid(True, alpha=0.3)
    output_axis.legend()

    control_axis.step(
        data["time"],
        data["control"],
        where="post",
        label="Управляющее воздействие u(t)",
    )
    control_axis.set_xlabel("Время, с")
    control_axis.set_ylabel("u(t)")
    control_axis.grid(True, alpha=0.3)
    control_axis.legend()

    figure.tight_layout()
    output_path = IMAGE_DIR / f"example_{experiment.key}_pid.png"
    figure.savefig(output_path, dpi=160, bbox_inches="tight")
    plt.close(figure)
    print(f"Создан график: {output_path}")


def save_comparison_plot(
    experiments: list[Experiment],
    results: dict[str, dict[str, list[float]]],
) -> None:
    """Save one figure comparing the three illustrative plant responses."""

    figure, axis = plt.subplots(figsize=(10, 5.5))
    for experiment in experiments:
        data = results[experiment.key]
        axis.plot(
            data["time"],
            data["output"],
            label=experiment.title,
            linewidth=2,
        )

    axis.axhline(1.0, linestyle="--", label="Задание r = 1.0")
    axis.set_title("Сравнение демонстрационных переходных процессов")
    axis.set_xlabel("Время, с")
    axis.set_ylabel("Выход объекта y(t)")
    axis.grid(True, alpha=0.3)
    axis.legend()
    figure.tight_layout()

    output_path = IMAGE_DIR / "example_all_models_comparison.png"
    figure.savefig(output_path, dpi=160, bbox_inches="tight")
    plt.close(figure)
    print(f"Создан график: {output_path}")


def build_experiments() -> list[Experiment]:
    """Return the exact hard-coded example values documented in readme.md."""

    common_steps = 200
    common_dt = 0.1
    target = 1.0

    return [
        Experiment(
            key="model16",
            title="Модель 1.6",
            setpoint=target,
            dt=common_dt,
            steps=common_steps,
            pid=PIDParameters(
                kp=2.0,
                ki=0.8,
                kd=0.03,
                min_output=0.0,
                max_output=12.0,
            ),
            plant_step=make_model16_step(
                a1=1.20,
                a2=-0.54,
                a3=0.068,
                b=0.10,
            ),
        ),
        Experiment(
            key="model28",
            title="Модель 2.8",
            setpoint=target,
            dt=common_dt,
            steps=common_steps,
            pid=PIDParameters(
                kp=1.2,
                ki=0.7,
                kd=0.02,
                min_output=0.0,
                max_output=4.0,
            ),
            plant_step=make_model28_step(
                a=0.01,
                b=0.5,
                c=0.001,
            ),
        ),
        Experiment(
            key="model310",
            title="Модель 3.10",
            setpoint=target,
            dt=common_dt,
            steps=common_steps,
            pid=PIDParameters(
                kp=2.0,
                ki=1.0,
                kd=0.02,
                min_output=0.0,
                max_output=10.0,
            ),
            plant_step=make_model310_step(
                a=0.5,
                b=0.0,
            ),
        ),
    ]


def main() -> int:
    IMAGE_DIR.mkdir(parents=True, exist_ok=True)
    experiments = build_experiments()
    results: dict[str, dict[str, list[float]]] = {}

    for experiment in experiments:
        data = run_experiment(experiment)
        results[experiment.key] = data
        save_experiment_plot(experiment, data)

        final_value = data["output"][-1]
        final_error = experiment.setpoint - final_value
        final_control = data["control"][-1]
        print(
            f"{experiment.title}: y_final={final_value:.6f}; "
            f"e_final={final_error:.6f}; u_final={final_control:.6f}"
        )

    save_comparison_plot(experiments, results)
    print("\nВсе демонстрационные графики сохранены в doc/img.")
    print("Числа являются примерами и не считываются из C++-программы.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
