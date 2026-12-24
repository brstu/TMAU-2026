"""Rebuild, run Google Test, measure coverage, then display Matplotlib figures."""
import csv
import gzip
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time
from datetime import datetime
import xml.etree.ElementTree as ET

LAB = Path(sys.argv[1]).resolve()
BUILD = Path(sys.argv[2]).resolve()
REPORTS = LAB / "reports"
REPORTS.mkdir(exist_ok=True)
os.chdir(BUILD)
os.environ.update(GCOV_PREFIX=".", GCOV_PREFIX_STRIP="999", LANG="C", LC_ALL="C")
GCC = BUILD / "gcc/bin/g++.exe"
LOG = REPORTS / "build.log"
LOG.write_text("", encoding="utf-8")

def command(args, **options):
    p = subprocess.run([str(a) for a in args], capture_output=True,
                       encoding="utf-8", errors="replace", **options)
    with LOG.open("a", encoding="utf-8") as f:
        f.write(p.stdout + p.stderr)
    if p.returncode:
        print(p.stdout + p.stderr)
        raise RuntimeError(f"Ошибка сборки или запуска. Подробности в {LOG}")
    return p

def build():
    print("Сборка программы и тестов...", flush=True)
    for folder in ("src", "test"):
        shutil.copytree(LAB / folder, BUILD / folder, dirs_exist_ok=True)
    common = [GCC, "-std=c++17", "-O0", "-Isrc", "-Igtest/include"]
    if not Path("gtest_main.o").exists():
        command(common + ["-Igtest", "-c", "gtest/src/gtest-all.cc", "gtest/src/gtest_main.cc"])
    for path in BUILD.glob("*.gcda"):
        path.unlink()
    files = ["models", "stability", "simulation", "console", "main"]
    command(common + ["--coverage", "-g", "-c"] + [f"src/{name}.cpp" for name in files])
    command(common + ["-c", "test/dynamics_test.cpp", "test/console_test.cpp"])
    link = [GCC, "-static", "--coverage"] + [f"{name}.o" for name in files[:-1]]
    command(link + ["main.o", "-o", "model.exe"])
    command(link + ["dynamics_test.o", "console_test.o", "gtest-all.o", "gtest_main.o",
                    "-o", "tests.exe"])

GROUPS = {
    "Dialog": "Ввод параметров и запись результатов",
    "Manual/Response": "Расчёт трёх моделей по ручным примерам",
    "AllModels/Rest": "Нулевой вход и состояние покоя",
    "UnitCircle/Pole": "Устойчивость и предупреждения",
    "StablePoles/Settling": "Сходимость к установившемуся значению",
    "Mesh/Euler": "Точность метода Эйлера",
    "Control/Excitation": "Ступень, импульс и синус",
    "LogInput": "Малые значения входного сигнала",
    "Signal": "Проверка допустимого типа сигнала",
    "Safety": "Остановка при переполнении",
}

def tests():
    discovered = command([BUILD / "tests.exe", "--gtest_list_tests"]).stdout
    names = []
    suite = ""
    for line in discovered.splitlines():
        name = line.split("#", 1)[0].strip()
        if not name:
            continue
        if not line.startswith(" ") and name.endswith("."):
            suite = name
        elif line.startswith(" ") and suite:
            names.append(suite + name)
    if not names:
        raise RuntimeError("Google Test не обнаружил тесты")
    total = len(names) + 2
    print(f"\nTest project: Variant 20 — {total} checks\n", flush=True)
    root = ET.Element("testsuites", tests=str(len(names)), failures="0", errors="0", disabled="0")
    failed = 0
    with (REPORTS / "tests.log").open("w", encoding="utf-8") as log:
        for index, name in enumerate(names, 1):
            print(f"      Start {index:2}: {name}", flush=True)
            started = time.perf_counter()
            result = subprocess.run([str(BUILD / "tests.exe"), f"--gtest_filter={name}",
                                     "--gtest_output=xml:single.xml", "--gtest_color=no"],
                                    capture_output=True, text=True, encoding="utf-8", errors="replace")
            elapsed = time.perf_counter() - started
            log.write(result.stdout + result.stderr)
            single = ET.parse("single.xml").getroot()
            if int(single.get("tests", 0)) != 1:
                raise RuntimeError(f"Ожидался один тест — {name}")
            failed += int(result.returncode != 0)
            root.extend(list(single))
            print(f"{index:2}/{total} Test #{index:2}: {name:.<76} "
                  f"{'Passed' if result.returncode == 0 else 'FAILED':>7}  {elapsed:.2f} sec", flush=True)
    root.set("failures", str(failed))
    ET.ElementTree(root).write("tests.xml", encoding="utf-8", xml_declaration=True)
    shutil.copyfile("tests.xml", REPORTS / "tests.xml")
    root = ET.parse("tests.xml").getroot()
    lines = []
    for suite in root:
        count = int(suite.get("tests", 0))
        bad = int(suite.get("failures", 0)) + int(suite.get("errors", 0))
        label = GROUPS.get(suite.get("name"), suite.get("name"))
        line = f"  {'Пройдено' if not bad else 'ОШИБКА':<9} {label:<48} {count - bad}/{count}"
        lines.append(line)
    count = int(root.get("tests", 0))
    passed = count - int(root.get("failures", 0)) - int(root.get("errors", 0))
    print(f"\n  {passed}/{count} {'PASSED' if passed == count else 'FAILED'}\n", flush=True)
    if failed:
        raise RuntimeError("Есть ошибки. Подробности в reports/tests.log")
    return lines, len(names)

def dialog(model, mode, steps=40):
    parts = [str(model), str(mode), "0"]
    if mode == 1:
        parts.append("1")
    parts += {1: ["0.8", "0.5", "0.2"], 2: ["0.7", "0.8"],
              3: ["0.5", "0.05", "1", "0.1"]}[model]
    return "\n".join(parts + [str(steps), ""])

def integration(unit_count):
    total = unit_count + 2
    name = "Program.DelayedImpulseCsv"
    print(f"      Start {unit_count + 1:2}: {name}", flush=True)
    started = time.perf_counter()
    answer = "1\n2\n0\n0.5\n2\n3\n3\n"
    command([BUILD / "model.exe"], input=answer)
    with open("simulation.csv", encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream, delimiter=";"))
    assert float(rows[-1]["y_tau"]) == 3.5, "Ошибка задержанного импульса"
    print(f"{unit_count + 1:2}/{total} Test #{unit_count + 1:2}: {name:.<76} "
          f" Passed  {time.perf_counter() - started:.2f} sec", flush=True)
    name = "Program.UnwritableCsv"
    print(f"      Start {total:2}: {name}", flush=True)
    started = time.perf_counter()
    blocked = BUILD / "blocked"
    (blocked / "simulation.csv").mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, GCOV_PREFIX="..")
    p = subprocess.run([str(BUILD / "model.exe")], input=answer, cwd=blocked, env=env,
                       capture_output=True, encoding="utf-8")
    assert p.returncode == 1 and "Cannot open simulation.csv" in p.stderr, "Ошибка проверки CSV"
    print(f"{total:2}/{total} Test #{total:2}: {name:.<76} "
          f" Passed  {time.perf_counter() - started:.2f} sec", flush=True)
    print(f"\n100% tests passed, 0 tests failed out of {total}\n", flush=True)
    (REPORTS / "test_summary.json").write_text(json.dumps({
        "total": total, "passed": total, "failed": 0, "skipped": 0,
        "unit": unit_count, "integration": 2,
        "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S")}, indent=2), encoding="utf-8")

def coverage():
    names = ["models", "stability", "simulation", "console", "main"]
    for name in names:
        if not Path(f"{name}.gcda").exists():
            raise RuntimeError("Не созданы счётчики покрытия")
    gcov = command([BUILD / "gcc/bin/gcov.exe", "-b", "-j", "-r"] +
                   [f"{n}.gcno" for n in names])
    (REPORTS / "coverage.txt").write_text(gcov.stdout, encoding="utf-8")
    totals = [0, 0, 0, 0, 0, 0]
    data = {}
    for name in names:
        with gzip.open(f"{name}.gcov.json.gz", "rt", encoding="utf-8") as stream:
            obj = json.load(stream)
        for file in obj["files"]:
            if not file["file"].replace("\\", "/").endswith(f"src/{name}.cpp"):
                continue
            lines, functions = file["lines"], file["functions"]
            branches = [b for line in lines for b in line.get("branches", [])]
            row = [sum(l["count"] > 0 for l in lines), len(lines),
                   sum(f["execution_count"] > 0 for f in functions), len(functions),
                   sum(b["count"] > 0 for b in branches), len(branches)]
            data[name + ".cpp"] = row
            totals = [a + b for a, b in zip(totals, row)]
    data["total"] = totals
    (REPORTS / "coverage.json").write_text(json.dumps(data, indent=2), encoding="utf-8")
    print(f"  Покрытие строк — {100 * totals[0] / totals[1]:.1f}%")
    print(f"  Покрытие функций — {100 * totals[2] / totals[3]:.1f}%")
    print(f"  Покрытие ветвей — {100 * totals[4] / totals[5]:.1f}%\n")
    return totals

def simulate():
    data = {}
    for model in range(1, 4):
        data[model] = []
        for mode in range(1, 4):
            command([BUILD / "model.exe"], input=dialog(model, mode))
            dest = REPORTS / f"model_{model}_signal_{mode}.csv"
            shutil.copyfile("simulation.csv", dest)
            with dest.open(encoding="utf-8", newline="") as stream:
                data[model].append(list(csv.DictReader(stream, delimiter=";")))
    return data

def main():
    build()
    summary, unit_count = tests()
    integration(unit_count)
    metrics = coverage()
    (REPORTS / "summary.txt").write_text("\n".join(summary) +
        f"\nМодульные тесты 39/39. Интеграционные проверки 2/2.\n"
        f"Строки {metrics[0]}/{metrics[1]}. Функции {metrics[2]}/{metrics[3]}. "
        f"Ветви {metrics[4]}/{metrics[5]}.\n", encoding="utf-8")
    data = simulate()
    print("Все проверки пройдены. Строю графики трёх моделей.", flush=True)
    from plot_models import show
    show(data, REPORTS, check="--check" in sys.argv)

if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        print(f"\nОшибка — {error}", flush=True)
        sys.exit(1)
