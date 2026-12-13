
import csv
from pathlib import Path
import matplotlib.pyplot as plt

ANNOTATION_OFFSET = "offset points"

base_dir = Path.cwd()
csv_file = base_dir / "results.csv"

if not csv_file.exists():
    csv_file = Path(__file__).resolve().parent.parent / "results.csv"

if not csv_file.exists():
    print("Файл results.csv не найден.")
    raise SystemExit(1)

with open(csv_file, "r", encoding="utf-8-sig", newline="") as file:
    sample = file.read(2048)
    file.seek(0)
    delimiter = csv.Sniffer().sniff(sample, delimiters=";,\t").delimiter
    reader = csv.DictReader(file, delimiter=delimiter)
    rows = list(reader)

if not rows:
    print("Файл results.csv пуст.")
    raise SystemExit(1)


def get_value(row, names, index):
    for key, value in row.items():
        normalized = key.strip().lower().replace(" ", "").replace("_", "")
        if normalized in names:
            return float(value.replace(",", "."))
    return float(list(row.values())[index].replace(",", "."))


tau = []
setpoint = []
output = []
control = []

for row in rows:
    tau.append(get_value(row, {"tau", "время", "номершага"}, 0))
    setpoint.append(get_value(row, {"setpoint", "заданное", "заданнаятемпература"}, 1))
    control.append(get_value(row, {"control", "управление", "управляющее"}, 3))
    output.append(get_value(row, {"output", "выход", "фактическаятемпература"}, 4))

fig, ax1 = plt.subplots(figsize=(12, 7))
ax2 = ax1.twinx()

line1, = ax1.plot(
    tau, setpoint,
    color="red",
    linestyle="--",
    linewidth=2.5,
    label="Заданная температура"
)

line2, = ax1.plot(
    tau, output,
    color="green",
    linewidth=2.5,
    label="Фактическая температура"
)

line3, = ax2.plot(
    tau, control,
    color="blue",
    linewidth=2.5,
    label="Управляющее воздействие ПИД-регулятора"
)

ax1.set_xlabel("Номер шага", fontsize=12)
ax1.set_ylabel("Температура (°C)", fontsize=12)
ax2.set_ylabel("Управляющее воздействие u(t)", fontsize=12)

ax1.set_title("Результаты моделирования ПИД-регулятора", fontsize=15)
ax1.grid(True, linestyle="--", alpha=0.5)

lines = [line1, line2, line3]
ax1.legend(
    lines,
    [line.get_label() for line in lines],
    loc="best",
    fontsize=10
)

ax1.annotate(
    "Заданная температура",
    xy=(tau[-1], setpoint[-1]),
    xytext=(-10, 12),
    textcoords=ANNOTATION_OFFSET,
    color="red",
    ha="right"
)

ax1.annotate(
    "Фактическая температура",
    xy=(tau[-1], output[-1]),
    xytext=(-10, 12),
    textcoords=ANNOTATION_OFFSET,
    color="green",
    ha="right"
)

ax2.annotate(
    "Управляющее воздействие",
    xy=(tau[-1], control[-1]),
    xytext=(-10, 12),
    textcoords=ANNOTATION_OFFSET,
    color="blue",
    ha="right"
)

fig.tight_layout()

output_file = base_dir / "results_plot.png"
plt.savefig(output_file, dpi=150)

print(f"График сохранен: {output_file}")

plt.show()
