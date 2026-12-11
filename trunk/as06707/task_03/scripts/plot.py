import pandas as pd
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import os

# --- БЛОК ИСПРАВЛЕНИЯ ПУТЕЙ ---
# Получаем абсолютный путь к папке, где лежит этот скрипт (scripts)
script_dir = os.path.dirname(os.path.abspath(__file__))
# Корень проекта — это на уровень выше
project_root = os.path.dirname(script_dir)
# Переходим в корень проекта
os.chdir(project_root)
# ------------------------------

# Создаем папку для картинок в корне проекта
os.makedirs("doc/img", exist_ok=True)

def plot_tuning():
    plt.figure(figsize=(10, 5))
    try:
        df_p = pd.read_csv("tune_p.csv")
        df_pi = pd.read_csv("tune_pi.csv")
        df_pid = pd.read_csv("tune_pid.csv")
        df_open = pd.read_csv("open_loop.csv")
        
        plt.plot(df_open['step'], df_open['y'], 'g--', label='Без регулятора')
        plt.plot(df_p['step'], df_p['y'], label='П-регулятор')
        plt.plot(df_pi['step'], df_pi['y'], label='ПИ-регулятор')
        plt.plot(df_pid['step'], df_pid['y'], label='ПИД-регулятор', linewidth=2)
        plt.axhline(25, color='gray', linestyle=':')
        
        plt.title("Сравнение П, ПИ и ПИД регуляторов (w=25)")
        plt.xlabel("Шаг (t)")
        plt.ylabel("Выход (y)")
        plt.legend()
        plt.grid(True)
        plt.savefig("doc/img/tuning_compare.png", dpi=150)
        print("Сохранено: doc/img/tuning_compare.png")
    except Exception as e:
        print(f"Ошибка при построении графиков настройки: {e}")

def plot_mode_b():
    plt.figure(figsize=(8, 5))
    try:
        df1 = pd.read_csv("modeb_eps05.csv")
        df2 = pd.read_csv("modeb_eps01.csv")
        
        plt.plot(df1['step'], df1['y'], label='eps = 0.5')
        plt.plot(df2['step'], df2['y'], label='eps = 0.1')
        plt.axhline(25, color='gray', linestyle='--')
        
        plt.title("Режим Б: до установившейся ошибки")
        plt.xlabel("Шаг (t)")
        plt.ylabel("Выход (y)")
        plt.legend()
        plt.grid(True)
        plt.savefig("doc/img/mode_b.png", dpi=150)
        print("Сохранено: doc/img/mode_b.png")
    except Exception as e:
        print(f"Ошибка при построении Режима Б: {e}")

if __name__ == "__main__":
    plot_tuning()
    plot_mode_b()