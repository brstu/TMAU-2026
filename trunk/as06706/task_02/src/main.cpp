#include "InputSignal.h"
#include "Models.h"
#include "ResultWriter.h"
#include "Simulator.h"
#include "StabilityAnalyzer.h"

#include <cmath>
#include <clocale>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace std;

int readInt(const string& prompt, int minValue, int maxValue, int defaultValue = -1) {
    string line;
    while (true) {
        cout << prompt;
        if (defaultValue >= minValue && defaultValue <= maxValue) {
            cout << " (по умолчанию " << defaultValue << ")";
        }
        cout << ": ";

        if (!getline(cin, line)) {
            if (defaultValue >= minValue && defaultValue <= maxValue) return defaultValue;
            cin.clear();
            continue;
        }

        if (line.find_first_not_of(" \t\r\n") == string::npos) {
            if (defaultValue >= minValue && defaultValue <= maxValue) return defaultValue;
            cout << "Ошибка: введите целое число от " << minValue << " до " << maxValue << ".\n";
            continue;
        }

        istringstream input(line);
        int value;
        if (char extra; (input >> value) && !(input >> extra) && value >= minValue && value <= maxValue) {
            return value;
        }

        cout << "Ошибка: введите целое число от " << minValue << " до " << maxValue << ".\n";
    }
}

double readDouble(const string& prompt, double defaultValue) {
    string line;
    while (true) {
        cout << prompt << " (по умолчанию " << defaultValue << "): ";
        if (!getline(cin, line)) {
            return defaultValue;
        }

        if (line.find_first_not_of(" \t\r\n") == string::npos) {
            return defaultValue;
        }

        istringstream input(line);
        double value;
        if (char extra; (input >> value) && !(input >> extra) && isfinite(value)) {
            return value;
        }

        cout << "Ошибка: введите конечное числовое значение или нажмите Enter для значения по умолчанию.\n";
    }
}

unique_ptr<Model> chooseModel(int choice) {
    if (choice == 1) {
        cout << "\nModel 1.2: y(t+1) = a*y(t) + b*u(t-k)\n";
        const double a = readDouble("Введите коэффициент a", 0.5);
        const double b = readDouble("Введите коэффициент b", 1.0);
        const int delay = readInt("Введите задержку k (1-100)", 1, 100, 2);

        const StabilityResult stability = StabilityAnalyzer::analyzeModel12(a);
        cout << '\n' << StabilityAnalyzer::warningMessage(stability) << '\n';

        return make_unique<Model12Linear>(a, b, delay);
    }

    if (choice == 2) {
        cout << "\nModel 2.4: y(t+1) = a*y(t)*cos(y(t)) + b*ln(1 + |u(t)|)\n";
        const double a = readDouble("Введите коэффициент a", 0.5);
        const double b = readDouble("Введите коэффициент b", 1.0);
        return make_unique<Model24Nonlinear>(a, b);
    }

    cout << "\nModel 3.6: dy/dt = a*y^3 + b*u; y(t+1) = y(t) + dt*(a*y(t)^3 + b*u(t))\n";
    const double a = readDouble("Введите коэффициент a", -0.1);
    const double b = readDouble("Введите коэффициент b", 1.0);
    return make_unique<Model36Differential>(a, b);
}

unique_ptr<InputSignal> chooseSignal(int choice) {
    if (choice == 1) return make_unique<StepSignal>();
    if (choice == 2) return make_unique<ImpulseSignal>();
    return make_unique<HarmonicSignal>();
}

int runPlotScript() {
#ifdef _WIN32
    int result = system("py -3 src/plot.py");
    if (result != 0) result = system("py -3 plot.py");
    if (result != 0) result = system("python src/plot.py");
    if (result != 0) result = system("python plot.py");
#else
    int result = system("python3 src/plot.py");
    if (result != 0) result = system("python3 plot.py");
    if (result != 0) result = system("python src/plot.py");
    if (result != 0) result = system("python plot.py");
#endif
    return result;
}

void setupWorkingDirectory(int argc, char* argv[]) {
    if (argc <= 0 || argv[0] == nullptr) return;

    try {
        const filesystem::path exePath = filesystem::absolute(argv[0]);
        if (!filesystem::exists(exePath)) return;

        filesystem::path candidate = exePath.parent_path();
        for (int level = 0; level < 4; ++level) {
            if (filesystem::exists(candidate / "plot.py")
                || filesystem::exists(candidate / "src" / "plot.py")) {
                filesystem::current_path(candidate);
                return;
            }
            if (candidate == candidate.parent_path()) {
                return;
            }
            candidate = candidate.parent_path();
        }
    }
    catch (const filesystem::filesystem_error& e) {
        cerr << "Предупреждение: ошибка файловой системы при поиске plot.py: " << e.what() << '\n';
    }
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#else
    setlocale(LC_ALL, "");
#endif

    setupWorkingDirectory(argc, argv);

    cout << "  МОДЕЛИРОВАНИЕ ОБЪЕКТА УПРАВЛЕНИЯ — ВАРИАНТ 2\n";
    cout << "  ЛАБОРАТОРНАЯ РАБОТА №2: ТЕСТЫ И АНАЛИЗ УСТОЙЧИВОСТИ\n";
    cout << "Доступные модели:\n";
    cout << "1. Model 1.2 — система с запаздыванием управления\n";
    cout << "2. Model 2.4 — логарифмическое взаимодействие\n";
    cout << "3. Model 3.6 — дифференциальное уравнение dy/dt = a*y^3 + b*u\n\n";

    const int modelChoice = readInt("Выберите модель (1-3)", 1, 3, 1);

    cout << "\nТип входного воздействия:\n";
    cout << "1. Ступенчатое: u(t) = 1\n";
    cout << "2. Импульсное: u(0) = 1, далее u(t) = 0\n";
    cout << "3. Гармоническое: u(t) = sin(t)\n";
    const int signalChoice = readInt("Выберите входное воздействие (1-3)", 1, 3, 1);

    const int n = readInt("Введите количество шагов моделирования n (1-10000)", 1, 10000, 20);
    double dt = 1.0;
    if (modelChoice == 3) {
        dt = readDouble("Введите шаг интегрирования dt (> 0)", 0.1);
        while (dt <= 0.0) {
            cout << "dt должен быть больше нуля.\n";
            dt = readDouble("Введите шаг интегрирования dt (> 0)", 0.1);
        }
    }

    unique_ptr<Model> model = chooseModel(modelChoice);
    unique_ptr<InputSignal> signal = chooseSignal(signalChoice);

    cout << "\nВыбрана модель: " << model->name() << '\n';
    cout << "Уравнение: " << model->formula() << '\n';
    cout << "Входное воздействие: " << signal->name() << '\n';
    cout << "Начальное состояние: y(0) = 0\n\n";

    const SimulationResult result = Simulator::run(*model, *signal, n, dt);
    if (!result.finite) {
        cerr << "Ошибка: результат стал бесконечным или неопределённым на шаге "
             << result.failedStep << ".\n";
        return 1;
    }

    ResultWriter::printTable(cout, result);

    const string csvName = "results.csv";
    if (!ResultWriter::writeCsv(csvName, result, model->name(), signal->name())) {
        cerr << "Не удалось создать файл " << csvName << ".\n";
        return 1;
    }

    cout << "\nТаблица сохранена в файл: " << csvName << '\n';
    cout << "\nПостроение графика...\n" << flush;
    if (runPlotScript() != 0) {
        cout << "Не удалось автоматически запустить plot.py. Убедитесь, что установлен Python и matplotlib.\n";
        cout << "Установка matplotlib: py -m pip install matplotlib\n";
    }

    cout << "\nМоделирование завершено.\n";
    return 0;
}
