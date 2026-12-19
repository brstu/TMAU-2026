from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


# Демонстрационные коэффициенты Model 1.6
CASES = {
    "Устойчивая": {
        "coefficients": (1.20, -0.54, 0.068),
        "color": "tab:blue",
        "marker": "o",
    },
    "Неустойчивая": {
        "coefficients": (2.20, -1.54, 0.408),
        "color": "tab:red",
        "marker": "X",
    },
}

STEPS = 40
INITIAL_VALUES = (1.0, 1.0, 1.0)


def find_project_root():
    """Находит корневую папку task_02."""
    script_dir = Path(__file__).resolve().parent

    for folder in (script_dir, *script_dir.parents):
        if folder.name.lower() == "task_02":
            return folder

        if (folder / "src").is_dir() and (folder / "test").is_dir():
            return folder

    raise FileNotFoundError(
        "Не удалось найти корень task_02. "
        "Поместите скрипт в task_02, task_02/src или task_02/doc."
    )


PROJECT_DIR = find_project_root()
DOC_DIR = PROJECT_DIR / "doc"

# Автоматическое создание doc, если папки ещё нет.
DOC_DIR.mkdir(parents=True, exist_ok=True)


def characteristic_roots(a1, a2, a3):
    """Корни уравнения z^3 - a1*z^2 - a2*z - a3 = 0."""
    return np.roots([1.0, -a1, -a2, -a3])


def simulate(a1, a2, a3, steps=STEPS):
    """Свободный переходный процесс при u(tau) = 0."""
    values = list(INITIAL_VALUES)

    for _ in range(steps):
        next_value = (
            a1 * values[-1]
            + a2 * values[-2]
            + a3 * values[-3]
        )
        values.append(next_value)

    return np.asarray(values[2:])


def build_z_plane():
    """Положение характеристических корней относительно единичной окружности."""
    fig, axes = plt.subplots(
        1, 2,
        figsize=(13, 6),
        constrained_layout=True
    )

    angle = np.linspace(0, 2 * np.pi, 700)

    for ax, (name, settings) in zip(axes, CASES.items()):
        a1, a2, a3 = settings["coefficients"]
        roots = characteristic_roots(a1, a2, a3)

        ax.plot(
            np.cos(angle),
            np.sin(angle),
            "--",
            color="black",
            linewidth=1.5,
            label="Единичная окружность |z| = 1"
        )

        ax.axhline(0, color="gray", linewidth=0.8)
        ax.axvline(0, color="gray", linewidth=0.8)

        ax.scatter(
            roots.real,
            roots.imag,
            s=100,
            marker=settings["marker"],
            color=settings["color"],
            edgecolor="black",
            label="Характеристические корни",
            zorder=3
        )

        for i, root in enumerate(roots, start=1):
            ax.annotate(
                f"z{i} = {root.real:.3f}{root.imag:+.3f}j\n"
                f"|z{i}| = {abs(root):.3f}",
                (root.real, root.imag),
                xytext=(8, 8 + (i - 1) * 3),
                textcoords="offset points",
                fontsize=8
            )

        max_modulus = np.max(np.abs(roots))
        status = "устойчива" if max_modulus < 1 else "неустойчива"

        ax.set_title(
            f"{name}: система {status}\n"
            f"a1={a1}, a2={a2}, a3={a3}; "
            f"max|z|={max_modulus:.3f}"
        )

        ax.set_xlabel("Re(z)")
        ax.set_ylabel("Im(z)")
        ax.set_aspect("equal", adjustable="box")
        ax.set_xlim(-1.35, 1.45)
        ax.set_ylim(-1.25, 1.25)
        ax.grid(True, linestyle=":", alpha=0.65)
        ax.legend(fontsize=8)

    fig.suptitle(
        "Характеристические корни Model 1.6 на Z-плоскости",
        fontsize=14
    )

    output = DOC_DIR / "stability_z_plane_model16.png"
    fig.savefig(output, dpi=180, bbox_inches="tight")
    plt.close(fig)

    return output


def build_response():
    """Сравнение затухания и расхождения свободного процесса."""
    fig, axes = plt.subplots(
        1, 2,
        figsize=(13, 5.5),
        constrained_layout=True
    )

    for ax, (name, settings) in zip(axes, CASES.items()):
        a1, a2, a3 = settings["coefficients"]
        response = simulate(a1, a2, a3)

        ax.plot(
            np.arange(len(response)),
            response,
            color=settings["color"],
            linewidth=2,
            label=name
        )

        ax.axhline(0, color="black", linewidth=0.8)

        ax.set_title(name)
        ax.set_xlabel("Дискретный шаг, τ")
        ax.set_ylabel("Выход y(τ)")
        ax.grid(True, linestyle=":", alpha=0.65)
        ax.legend()

        ax.text(
            0.03, 0.97,
            "Начальные условия: y(-2)=y(-1)=y(0)=1\n"
            "Вход: u(τ)=0",
            transform=ax.transAxes,
            va="top",
            fontsize=8
        )

    fig.suptitle(
        "Свободный переходный процесс Model 1.6",
        fontsize=14
    )

    output = DOC_DIR / "stability_response_model16.png"
    fig.savefig(output, dpi=180, bbox_inches="tight")
    plt.close(fig)

    return output


def main():
    print("Построение графиков устойчивости Model 1.6")
    print(f"Каталог проекта: {PROJECT_DIR}")
    print(f"Каталог изображений: {DOC_DIR}")
    print()

    z_plane = build_z_plane()
    response = build_response()

    print("Графики успешно созданы:")
    print(z_plane)
    print(response)


if __name__ == "__main__":
    main()