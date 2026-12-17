import csv
import sys
from pathlib import Path

import matplotlib.pyplot as plt


def resolve_safe_csv(raw_arg: str | None) -> Path:
    base_dir = Path(__file__).resolve().parent
    candidate = (base_dir / (raw_arg or "pid_result.csv")).resolve()
    try:
        candidate.relative_to(base_dir)
    except ValueError as exc:
        raise ValueError("Допускаются только CSV-файлы внутри каталога src/.") from exc
    if not candidate.is_file():
        raise FileNotFoundError(f"Файл не найден: {candidate.name}")
    return candidate


def load_pid_csv(csv_path: Path):
    model_name = "PID Control"
    steps, times, setpoints, outputs, errors, controls = [], [], [], [], [], []
    with csv_path.open("r", encoding="utf-8", newline="") as handle:
        first_line = handle.readline()
        if first_line.startswith("# model="):
            model_name = first_line.split("=", 1)[1].strip()
        else:
            handle.seek(0)
        reader = csv.DictReader(handle)
        for row in reader:
            steps.append(int(row["step"]))
            times.append(float(row["time"]))
            setpoints.append(float(row["setpoint"]))
            outputs.append(float(row["output"]))
            errors.append(float(row["error"]))
            controls.append(float(row["control"]))
    return model_name, steps, times, setpoints, outputs, errors, controls


def main():
    arg = sys.argv[1] if len(sys.argv) > 1 else None
    csv_path = resolve_safe_csv(arg)
    model_name, steps, times, setpoints, outputs, errors, controls = load_pid_csv(csv_path)

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10.0, 6.8), sharex=True)

    ax1.step(times, setpoints, where="post", linestyle="--", color="#475569", linewidth=1.6, label="Уставка w(t)")
    ax1.plot(times, outputs, color="#0284c7", linewidth=2.1, label="Выход объекта y(t)")
    ax1.set_title(f"Переходный процесс САУ с ПИД-регулятором ({model_name})", fontsize=12, fontweight="bold")
    ax1.set_ylabel("Температура / выход y(t)")
    ax1.grid(True, linestyle=":", alpha=0.6)
    ax1.legend(loc="best", frameon=True)

    ax2.plot(times, controls, color="#dc2626", linewidth=1.9, label="Управление u(t)")
    ax2.plot(times, errors, color="#d97706", linewidth=1.5, linestyle="-.", label="Ошибка e(t)")
    ax2.axhline(0.0, color="#94a3b8", linewidth=0.9)
    ax2.set_xlabel(f"Время t (всего шагов: {len(steps)})")
    ax2.set_ylabel("Сигнал u(t), e(t)")
    ax2.grid(True, linestyle=":", alpha=0.6)
    ax2.legend(loc="best", frameon=True)

    fig.tight_layout()
    out_png = csv_path.with_suffix(".png")
    fig.savefig(out_png, dpi=150, bbox_inches="tight")
    print(f"График сохранён: {out_png.name}")
    plt.show()


if __name__ == "__main__":
    main()
