#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Model1_1.h"
#include "Model2_5.h"
#include "Model3_9.h"
#include "PIDController.h"
#include "SimulationEngine.h"
#include "CSVExporter.h"

using namespace std;
namespace fs = std::filesystem;

static string readLine(const string& prompt) {
    cout << prompt;
    string line;
    getline(cin, line);
    return line;
}

static double readDouble(const string& prompt, double def,
                         double minVal, double maxVal) {
    for (;;) {
        const string line = readLine(prompt + " [" + to_string(def) + "]: ");
        if (line.empty()) return def;

        istringstream in(line);
        double value = 0.0;
        char extra = 0;
        if (!(in >> value) || (in >> extra) ||
            !isfinite(value) || value < minVal || value > maxVal) {
            cout << "Ошибка: введите число от " << minVal
                 << " до " << maxVal << ".\n";
            continue;
        }
        return value;
    }
}

static int readInt(const string& prompt, int def,
                   int minVal, int maxVal) {
    for (;;) {
        const string line = readLine(prompt + " [" + to_string(def) + "]: ");
        if (line.empty()) return def;

        istringstream in(line);
        int value = 0;
        char extra = 0;
        if (!(in >> value) || (in >> extra) ||
            value < minVal || value > maxVal) {
            cout << "Ошибка: введите целое от " << minVal
                 << " до " << maxVal << ".\n";
            continue;
        }
        return value;
    }
}

static void runPython(const string& arg) {
    string cmd = "python scripts/plot.py " + arg;
    int res = system(cmd.c_str());
    if (res != 0) {
        cmd = "py -3 scripts/plot.py " + arg;
        res = system(cmd.c_str());
    }
    if (res != 0) {
        cout << "Не удалось запустить Python/plot.py. "
             << "Проверьте установку Python и matplotlib.\n";
    }
}

static void runDemo() {
    cout << "=== Автодемо: П / ПИ / ПИД, открытый контур, Режим Б ===\n";

    Model1_1 lin(0.5, 2.0, 0.0);
    const double dt = 1.0;

    // П-регулятор
    lin.reset();
    PIDController pOnly(0.1, 0.0, 0.0, dt, -100.0, 100.0);
    SimulationEngine ep(lin, pOnly, dt);
    CSVExporter::export_closed_loop("tune_p.csv", ep.run_mode_a(25.0, 50));

    // ПИ-регулятор
    lin.reset();
    PIDController piOnly(0.1, 0.05, 0.0, dt, -100.0, 100.0);
    SimulationEngine epi(lin, piOnly, dt);
    CSVExporter::export_closed_loop("tune_pi.csv", epi.run_mode_a(25.0, 50));

    // ПИД-регулятор
    lin.reset();
    PIDController pid(0.1, 0.05, 0.01, dt, -100.0, 100.0);
    SimulationEngine epid(lin, pid, dt);
    CSVExporter::export_closed_loop("tune_pid.csv", epid.run_mode_a(25.0, 50));

    // Открытый контур (внутри run_open_loop сам сбрасывает модель)
    CSVExporter::export_closed_loop("open_loop.csv",
        SimulationEngine::run_open_loop(lin, 6.25, 50, dt));

    // Режим Б: оба прогона стартуют с y = 0
    lin.reset();
    PIDController pidB(0.1, 0.05, 0.01, dt, -100.0, 100.0);
    SimulationEngine engB(lin, pidB, dt);
    engB.reset_engine();
    CSVExporter::export_closed_loop("modeb_eps05.csv",
        engB.run_mode_b(25.0, 0.5, 5000, 0.0, 3));
    engB.reset_engine();
    CSVExporter::export_closed_loop("modeb_eps01.csv",
        engB.run_mode_b(25.0, 0.1, 5000, 0.0, 3));

    // Разные заданные температуры: w = 25, 50, 75
    auto runSetpoint = [&](double w, const char* file) {
        lin.reset();
        PIDController p(0.1, 0.05, 0.01, dt, -100.0, 100.0);
        SimulationEngine e(lin, p, dt);
        CSVExporter::export_closed_loop(file, e.run_mode_a(w, 50));
    };
    runSetpoint(25.0, "set25.csv");
    runSetpoint(50.0, "set50.csv");
    runSetpoint(75.0, "set75.csv");

    runPython("");
}

static void runManual() {
    cout << "\n--- Ручной режим ---\n";

    const int modelChoice = readInt(
        "Модель (1 - линейная, 2 - нелинейная, 3 - дифф. уравнение)",
        1, 1, 3);

    const double defaultW =
        (modelChoice == 1) ? 25.0 :
        (modelChoice == 2) ? 1.0 : 10.0;

    const int mode = readInt(
        "Режим (1 - фиксированное число шагов, 2 - до установления)",
        1, 1, 2);

    const double w = readDouble("Заданное значение w", defaultW, -1000.0, 1000.0);
    const double disturbance = readDouble("Постоянное возмущение z", 0.0, -1000.0, 1000.0);
    const double dt = readDouble("Шаг времени dt", 1.0, 1e-6, 10.0);
    const int steps = readInt("Число шагов", 50, 1, 100000);

    double eps = 0.1;
    int maxSteps = 5000;
    int stableSamples = 3;

    if (mode == 2) {
        eps = readDouble("Допуск epsilon", 0.1, 1e-9, 1000.0);
        maxSteps = readInt("Максимум шагов", 5000, 1, 1000000);
        stableSamples = readInt("Тактов подряд ниже epsilon", 3, 1, 1000);
    }

    const double defKp = (modelChoice == 2) ? 0.5 : 0.1;
    const double defKi = (modelChoice == 2) ? 0.1 : 0.05;
    const double defKd = (modelChoice == 2) ? 0.0 : 0.01;

    const double kp = readDouble("Kp", defKp, 0.0, 1000.0);
    const double ki = readDouble("Ki", defKi, 0.0, 1000.0);
    const double kd = readDouble("Kd", defKd, 0.0, 1000.0);

    const double uMin = readDouble("Минимум управления", -100.0, -1e6, 1e6);
    double uMax = 0.0;
    for (;;) {
        uMax = readDouble("Максимум управления", 100.0, -1e6, 1e6);
        if (uMax > uMin) break;
        cout << "Ошибка: максимум должен быть больше минимума ("
             << uMin << ").\n";
    }

    unique_ptr<IPlant> plant;
    if (modelChoice == 1) {
        plant = make_unique<Model1_1>(0.5, 2.0, 0.0);
    } else if (modelChoice == 2) {
        plant = make_unique<Model2_5>(0.5, 2.0, 0.0);
    } else {
        plant = make_unique<Model3_9>(2.0, dt, 0.0);
    }

    PIDController pid(kp, ki, kd, dt, uMin, uMax);
    SimulationEngine eng(*plant, pid, dt);

    vector<SimStep> data;
    if (mode == 1) {
        data = eng.run_mode_a(w, steps, disturbance);
    } else {
        data = eng.run_mode_b(w, eps, maxSteps, disturbance, stableSamples);
    }

    cout << "\nМодель: " << plant->get_name() << "\n";
    cout << setw(6) << "step"
         << setw(12) << "time"
         << setw(12) << "w"
         << setw(12) << "e"
         << setw(12) << "u"
         << setw(12) << "y"
         << setw(12) << "z" << "\n";
    cout << string(78, '-') << "\n";

    cout << fixed << setprecision(4);
    for (size_t i = 0; i < data.size(); ++i) {
        const bool visible = (i < 10) || (i + 1 == data.size());
        if (visible) {
            const auto& s = data[i];
            cout << setw(6) << s.step
                 << setw(12) << s.time
                 << setw(12) << s.w
                 << setw(12) << s.e
                 << setw(12) << s.u
                 << setw(12) << s.y
                 << setw(12) << s.disturbance << "\n";
        } else if (i == 10) {
            cout << "...\n";
        }
    }

    CSVExporter::export_closed_loop("manual_result.csv", data);
    cout << "\nСохранено: manual_result.csv\n";

    runPython("manual");
    system("pause");
}

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul");
#endif

    // Ищем корень проекта (где лежит scripts/plot.py).
    fs::path root = fs::current_path();
    while (!fs::exists(root / "scripts" / "plot.py") && root.has_parent_path()) {
        root = root.parent_path();
    }
    if (fs::exists(root / "scripts" / "plot.py")) {
        fs::current_path(root);
    }

    try {
        runDemo();

        cout << "\nДемонстрация завершена.\n";
        const int goManual = readInt(
            "Перейти в ручной режим? (1 - да, 0 - выход)", 0, 0, 1);

        if (goManual == 1) {
            runManual();
        }
    } catch (const exception& e) {
        cerr << "\nОшибка: " << e.what() << "\n";
        return 1;
    }

    return 0;
}