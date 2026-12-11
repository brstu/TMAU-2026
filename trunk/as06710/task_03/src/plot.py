"""Строит переходный процесс САУ в стиле обычного matplotlib:
зелёный - объект без регулятора, синий - y(t) с регулятором, красный - u(t).

Запуск: python plot.py [results.csv] [result.png] ["заголовок"]
"""
import csv
import sys
import os

import matplotlib.pyplot as plt

csv_path = os.path.basename(sys.argv[1]) if len(sys.argv) > 1 else "results.csv"
png_path = os.path.basename(sys.argv[2]) if len(sys.argv) > 2 else "result.png"
title = sys.argv[3] if len(sys.argv) > 3 else ""

t, w, u, y, y_open = [], [], [], [], []
with open(csv_path, "r", encoding="utf-8") as file:
    for row in csv.DictReader(file):
        t.append(float(row["t"]))
        w.append(float(row["w"]))
        u.append(float(row["u"]))
        y.append(float(row["y"]))
        y_open.append(float(row["y_open"]))

fig, ax = plt.subplots(figsize=(9.5, 6.2))

ax.plot(t, y_open, color="#00e000", linewidth=1.8, label="объект без регулятора")
ax.plot(t, y, color="blue", linewidth=1.8, label="y(t) - выход с регулятором")
ax.plot(t, u, color="red", linewidth=1.8, label="u(t) - управляющее воздействие")
ax.axhline(w[0], color="black", linewidth=0.8, linestyle="--", label=f"w = {w[0]:g}")

ax.grid(True, linestyle=":", linewidth=0.8)
ax.set_xlim(t[0], t[-1])

core = y + u + [w[0], 0.0]
lo, hi = min(core), max(core)
pad = 0.08 * (hi - lo if hi > lo else 1.0)
lo_all, hi_all = min(lo, min(y_open)), max(hi, max(y_open))
if hi_all - lo_all > 3 * (hi - lo + 1e-12):
    ax.set_ylim(lo - pad, hi + pad)
else:
    ax.set_ylim(lo_all - pad, hi_all + pad)

ax.set_xlabel("t")
if title:
    ax.set_title(title)
ax.legend(loc="best", fontsize=9, framealpha=0.95)

fig.tight_layout()
fig.savefig(png_path, dpi=120)
print(f"График сохранён в {png_path}")

if plt.get_backend().lower() != "agg":
    plt.show()