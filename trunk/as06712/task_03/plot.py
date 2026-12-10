import pandas as pd
import matplotlib.pyplot as plt
import os

# Проверяем, существует ли папка doc, и создаем её, если нет
# (Скрипт запускается из папки build, поэтому путь ../doc)
doc_dir = "../doc"
if not os.path.exists(doc_dir):
    os.makedirs(doc_dir)

try:
    df = pd.read_csv("sim_data.csv")
    
    plt.figure(figsize=(10, 5))
    plt.plot(df['step'], df['target'], 'r--', label='Target (Setpoint)')
    plt.plot(df['step'], df['actual'], 'b-', linewidth=2, label='Actual y(k)')
    plt.plot(df['step'], df['control'], 'g-', label='Control u(k)')
    
    plt.title('Переходный процесс САУ (PID) - Вариант 03')
    plt.xlabel('Шаг моделирования (k)')
    plt.ylabel('Значение')
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    
    # Сохраняем график в папку doc
    save_path = os.path.join(doc_dir, "graph.png")
    plt.savefig(save_path, dpi=150)
    print(f"График успешно сохранен в: {save_path}")
    
    plt.show()
except Exception as e:
    print(f"Ошибка визуализации: {e}")