import csv
from pathlib import Path
import matplotlib.pyplot as plt
import sys

def main():
    # Аргумент, чтобы понимать, для какой модели строим (например, "linear")
    model_name = sys.argv[1] if len(sys.argv) > 1 else "model"
    
    csv_path = Path("doc/results.csv")
    if not csv_path.exists():
        print("No data found. Run the C++ program first.")
        return
    
    steps, y_vals, u_vals, w_vals = [], [], [], []
    with open(csv_path, "r") as f:
        reader = csv.DictReader(f)
        for row in reader:
            steps.append(int(row["step"]))
            y_vals.append(float(row["y"]))
            u_vals.append(float(row["u"]))
            w_vals.append(float(row["w"]))
            
    fig, ax1 = plt.subplots(figsize=(10, 6))
    
    # 1. Зеленая линия (уставка)
    ax1.plot(steps, w_vals, color='green', linestyle='-', alpha=0.5, label="Желаемый сигнал (без регулятора)")

    # 2. Синяя линия - выход объекта с ПИД-регулятором
    ax1.plot(steps, y_vals, color='blue', label="Выход y(t) с ПИД", linewidth=2)
    
    # 3. Красная линия - управляющее воздействие
    ax1.plot(steps, u_vals, color='red', label="Управление u(t)", linewidth=1.5)

    ax1.set_xlabel("Шаги симуляции (t)")
    ax1.set_ylabel("Значения")
    ax1.set_title(f"Переходный процесс для {model_name}")
    ax1.grid(True, linestyle="--", alpha=0.7)
    ax1.legend()
    
    plt.tight_layout()
    
    # Сохраняем картинку в файл
    img_dir = Path("doc/images")
    img_dir.mkdir(parents=True, exist_ok=True)
    out_path = img_dir / f"transient_{model_name}.png"
    plt.savefig(out_path, dpi=150)
    print(f"Plot saved to {out_path}")
    
    # 🔥 ВОТ ЭТА СТРОКА ЗАСТАВИТ ОКНО С ГРАФИКОМ ВЫЛЕТЕТЬ
    plt.show()

if __name__ == "__main__":
    main()