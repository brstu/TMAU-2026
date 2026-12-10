import csv
import os
import sys

try:
    import matplotlib.pyplot as plt
except ImportError:
    sys.exit("Нет библиотеки matplotlib. Установите: python -m pip install matplotlib")

task_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
build_dir = os.path.join(task_dir, 'src', 'build')
images_dir = os.path.join(task_dir, 'doc', 'images')

models = [
    ('model1_8_results.csv', 'Model 1.8 (Generalized Autoregressive Linear)', 'model1_8.png'),
    ('model2_2_results.csv', 'Model 2.2 (Actuator Saturation Non-linearity)', 'model2_2.png'),
    ('model3_6_results.csv', 'Model 3.6 (Cubic Growth and Control)', 'model3_6.png')
]


def read_csv(path):
    with open(path, newline='') as f:
        rows = list(csv.DictReader(f))
    return {column: [float(row[column]) for row in rows] for column in rows[0]}


choice = int(sys.argv[1]) if len(sys.argv) > 1 else 0

os.makedirs(images_dir, exist_ok=True)
built = 0

for number, (csv_name, title, output_img) in enumerate(models, start=1):
    if choice not in (0, number):
        continue

    csv_path = os.path.join(build_dir, csv_name)

    if not os.path.exists(csv_path):
        print(f"Файл {csv_name} не найден, график не построен")
        continue

    data = read_csv(csv_path)

    plt.figure(figsize=(10, 6))
    plt.title(title, fontsize=14)
    plt.plot(data['tau'], data['y_step'], 'b-', label='y (Step Input)', linewidth=2)
    plt.plot(data['tau'], data['y_impulse'], 'g--', label='y (Impulse Input)', linewidth=2)
    plt.plot(data['tau'], data['y_harmonic'], 'm-.', label='y (Harmonic Input)', linewidth=2)
    plt.xlabel('Tau', fontsize=12)
    plt.ylabel('Output y(tau)', fontsize=12)
    plt.grid(True, linestyle='--', alpha=0.7)
    plt.legend(fontsize=11)
    plt.tight_layout()

    plt.savefig(os.path.join(images_dir, output_img))
    plt.close()
    built += 1
    print(f"График сохранен в doc/images: {output_img}")

sys.exit(0 if built else 1)
