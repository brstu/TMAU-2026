#include "CsvLogger.h"
#include "Models.h"
#include "PidController.h"
#include "Simulation.h"

#include <algorithm>
#include <clocale>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace std;

namespace {

struct ExperimentSpec {
    string name;
    int plant = 1;
    SimulationConfig config;
    double kp = 0.0;
    double ki = 0.0;
    double kd = 0.0;
    double uMin = -10.0;
    double uMax = 10.0;
    double a = 0.8;
    double b = 1.0;
    double c = 0.1;
    string csvPath;
    bool printTable = false;
};

int readInt(const string& prompt, int minValue, int maxValue, int defaultValue) {
    string line;
    while (true) {
        cout << prompt << " (" << minValue << "-" << maxValue
             << ", по умолчанию " << defaultValue << "): ";
        if (!getline(cin, line)) return defaultValue;
        if (line.find_first_not_of(" \t\r\n") == string::npos) return defaultValue;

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
        if (!getline(cin, line)) return defaultValue;
        if (line.find_first_not_of(" \t\r\n") == string::npos) return defaultValue;

        istringstream input(line);
        double value;
        if (char extra; (input >> value) && !(input >> extra) && isfinite(value)) {
            return value;
        }
        cout << "Ошибка: введите конечное число.\n";
    }
}

string readLine(const string& prompt, const string& defaultValue) {
    cout << prompt << " (по умолчанию " << defaultValue << "): ";
    string line;
    if (!getline(cin, line) || line.empty()) return defaultValue;
    return line;
}

unique_ptr<Model> makePlant(const ExperimentSpec& spec) {
    if (spec.plant == 1) {
        return make_unique<Model14Linear>(spec.a, spec.b);
    }
    if (spec.plant == 2) {
        return make_unique<Model28Nonlinear>(spec.a, spec.b, spec.c);
    }
    return make_unique<Model32Differential>(spec.b);
}

string plantName(const ExperimentSpec& spec) {
    if (spec.plant == 1) return "Model 1.4";
    if (spec.plant == 2) return "Model 2.8";
    return "Model 3.2";
}

void printTable(const vector<SimulationRow>& rows) {
    cout << left << setw(8) << "Шаг"
         << setw(10) << "Время"
         << setw(12) << "Уставка"
         << setw(14) << "Выход"
         << setw(14) << "Ошибка"
         << setw(14) << "Команда" << '\n';
    cout << string(72, '-') << '\n';
    cout << fixed << setprecision(6);
    for (const SimulationRow& row : rows) {
        cout << left << setw(8) << row.step
             << setw(10) << row.time
             << setw(12) << row.target
             << setw(14) << row.output
             << setw(14) << row.error
             << setw(14) << row.command << '\n';
    }
}

void printSummary(const ExperimentSpec& spec, const SimulationSummary& summary) {
    cout << "Эксперимент: " << spec.name << " (" << plantName(spec) << ")\n";
    cout << "  Шагов: " << summary.steps
         << ", установилась: " << (summary.settled ? "да" : "нет")
         << ", перерегулирование: " << fixed << setprecision(2) << summary.overshootPercent << " %\n";
    cout << "  Установление (5%): "
         << (summary.settlingStep >= 0 ? to_string(summary.settlingStep) : string("не достигнуто"))
         << ", IAE: " << setprecision(6) << summary.iae
         << ", ISE: " << summary.ise
         << ", ошибка в конце: " << summary.finalError << "\n";
}

SimulationSummary runExperiment(const ExperimentSpec& spec, bool printResults) {
    unique_ptr<Model> model = makePlant(spec);
    PidController pid(spec.kp, spec.ki, spec.kd, spec.config.dt, spec.uMin, spec.uMax, true);
    SimulationSummary summary;
    const vector<SimulationRow> rows =
        Simulation::run(*model, pid, spec.config, &summary);

    if (printResults && spec.printTable) {
        printTable(rows);
        cout << '\n';
    }
    if (printResults) {
        printSummary(spec, summary);
    }

    if (!spec.csvPath.empty()) {
        if (!CsvLogger::write(spec.csvPath, rows)) {
            cerr << "Не удалось записать CSV: " << spec.csvPath << '\n';
        }
    }
    return summary;
}

int runPlotScript(const string& argument) {
    const string command = "py -3 src/plot_results.py " + argument;
#ifdef _WIN32
    int result = system(command.c_str());
    if (result != 0) {
        const string fallback = "python src/plot_results.py " + argument;
        result = system(fallback.c_str());
    }
#else
    int result = system(("python3 src/plot_results.py " + argument).c_str());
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
            if (filesystem::exists(candidate / "src" / "plot_results.py")) {
                filesystem::current_path(candidate);
                return;
            }
            if (candidate == candidate.parent_path()) {
                return;
            }
            candidate = candidate.parent_path();
        }
    }
    catch (const filesystem::filesystem_error& error) {
        cerr << "Предупреждение: не удалось определить рабочий каталог: "
             << error.what() << '\n';
    }
}

ExperimentSpec defaultExperiment(int plant, double setpoint, StopMode mode) {
    ExperimentSpec spec;
    spec.plant = plant;
    spec.config.mode = mode;
    spec.config.setpoint = setpoint;
    spec.config.maxSteps = mode == StopMode::Tolerance ? 300 : 200;
    spec.config.dt = 0.5;
    spec.config.epsilon = 1e-3;

    if (plant == 1) {
        spec.kp = 0.05;
        spec.ki = 0.2;
        spec.kd = 0.0;
        spec.a = 0.8;
        spec.b = 1.0;
        spec.uMin = -100.0;
        spec.uMax = 100.0;
    } else if (plant == 2) {
        spec.kp = 0.8;
        spec.ki = 0.2;
        spec.kd = 0.02;
        spec.a = 1.0;
        spec.b = 0.2;
        spec.c = 0.1;
        spec.uMin = -2.0;
        spec.uMax = 2.0;
    } else {
        spec.kp = 0.55;
        spec.ki = 0.08;
        spec.kd = 0.3;
        spec.a = 0.8;
        spec.b = 1.0;
        spec.uMin = -5.0;
        spec.uMax = 5.0;
    }
    return spec;
}

int runExamples(bool runPlot) {
    const filesystem::path dataDir = "doc/data";
    filesystem::create_directories(dataDir);

    vector<ExperimentSpec> experiments;

    auto add = [&](const string& name, int plant, double setpoint, StopMode mode,
                   double kp, double ki, double kd) {
        ExperimentSpec spec = defaultExperiment(plant, setpoint, mode);
        spec.name = name;
        spec.kp = kp;
        spec.ki = ki;
        spec.kd = kd;
        spec.csvPath = (dataDir / (name + ".csv")).string();
        experiments.push_back(spec);
    };

    add("linear_sp05", 1, 0.5, StopMode::FixedSteps, 0.05, 0.2, 0.0);
    experiments.back().config.maxSteps = 400;
    add("nonlinear_sp03", 2, 0.3, StopMode::FixedSteps, 0.8, 0.2, 0.02);
    add("nonlinear_sp05", 2, 0.5, StopMode::FixedSteps, 0.8, 0.2, 0.02);
    add("diff_sp1", 3, 1.0, StopMode::FixedSteps, 0.55, 0.08, 0.3);
    add("diff_sp2", 3, 2.0, StopMode::FixedSteps, 0.55, 0.08, 0.3);
    add("diff_modeb", 3, 2.0, StopMode::Tolerance, 0.55, 0.08, 0.3);

    add("tuning_p", 3, 1.0, StopMode::FixedSteps, 0.2, 0.0, 0.0);
    add("tuning_pi", 3, 1.0, StopMode::FixedSteps, 0.4, 0.1, 0.0);
    add("tuning_pid", 3, 1.0, StopMode::FixedSteps, 0.55, 0.08, 0.3);

    cout << "  ДЕМОНСТРАЦИОННЫЕ ЭКСПЕРИМЕНТЫ (ВАРИАНТ 14)\n";
    cout << "============================================================\n";
    for (const ExperimentSpec& spec : experiments) {
        runExperiment(spec, true);
        cout << '\n';
    }

    cout << "CSV-файлы сохранены в " << filesystem::absolute(dataDir).string() << '\n';
    if (runPlot) {
        cout << "Построение графиков...\n";
        runPlotScript("--examples");
    }
    return 0;
}

void printUsage() {
    cout << "Использование:\n"
         << "  as06722_task03 --examples [--no-plot]\n"
         << "  as06722_task03 --plant 1 --setpoint 1 --mode A --steps 200 --dt 0.5\n"
         << "          --kp 0.8 --ki 0.4 --kd 0.05 --umin -10 --umax 10\n"
         << "          [--csv results.csv] [--no-plot]\n"
         << "  as06722_task03     (интерактивный режим)\n";
}

int runInteractive() {
    cout << "  СИСТЕМА АВТОМАТИЧЕСКОГО УПРАВЛЕНИЯ — ВАРИАНТ 14\n";
    cout << "  1. Model 1.4 — дискретный интегратор с потерями\n";
    cout << "  2. Model 2.8 — логистическая модель с возмущением\n";
    cout << "  3. Model 3.2 — дифференциальное уравнение dy/dt = b*u\n\n";

    const int plant = readInt("Выберите объект управления", 1, 3, 1);
    ExperimentSpec spec = defaultExperiment(plant, 1.0, StopMode::FixedSteps);
    spec.name = "interactive";

    cout << "Режим: 1 — фиксированное число шагов (А), 2 — до допуска (Б)\n";
    spec.config.mode = readInt("Выберите режим", 1, 2, 1) == 1
                           ? StopMode::FixedSteps
                           : StopMode::Tolerance;
    spec.config.maxSteps = readInt("Максимальное число шагов", 1, 10000,
                                   spec.config.mode == StopMode::Tolerance ? 300 : 200);
    spec.config.dt = readDouble("Шаг дискретизации dt", spec.config.dt);
    spec.config.setpoint = readDouble("Уставка", spec.config.setpoint);
    if (spec.config.mode == StopMode::Tolerance) {
        spec.config.epsilon = readDouble("Допуск по ошибке", spec.config.epsilon);
    }

    spec.kp = readDouble("Kp", spec.kp);
    spec.ki = readDouble("Ki", spec.ki);
    spec.kd = readDouble("Kd", spec.kd);
    spec.uMin = readDouble("Нижняя граница управления", spec.uMin);
    spec.uMax = readDouble("Верхняя граница управления", spec.uMax);
    spec.csvPath = readLine("Файл CSV", "results.csv");
    spec.printTable = true;

    const SimulationSummary summary = runExperiment(spec, true);
    (void)summary;

    cout << "\nПостроение графика...\n";
    runPlotScript("results.csv");
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#else
    setlocale(LC_ALL, "");
#endif
    setupWorkingDirectory(argc, argv);

    bool examples = false;
    bool noPlot = false;
    bool quiet = false;

    int plantArg = 1;
    StopMode modeArg = StopMode::FixedSteps;
    double setpointArg = 1.0;
    optional<int> stepsArg;
    optional<double> dtArg;
    optional<double> epsilonArg;
    optional<double> kpArg;
    optional<double> kiArg;
    optional<double> kdArg;
    optional<double> uMinArg;
    optional<double> uMaxArg;
    optional<double> aArg;
    optional<double> bArg;
    optional<double> cArg;
    string csvArg;

    for (int index = 1; index < argc; ++index) {
        const string key = argv[index];
        auto value = [&](const string& option) -> string {
            if (index + 1 >= argc) {
                cerr << "Нет значения для " << option << '\n';
                std::exit(2);
            }
            return argv[++index];
        };

        if (key == "--examples" || key == "--demo") {
            examples = true;
        } else if (key == "--no-plot") {
            noPlot = true;
        } else if (key == "--quiet") {
            quiet = true;
        } else if (key == "--help") {
            printUsage();
            return 0;
        } else if (key == "--plant") {
            plantArg = stoi(value(key));
        } else if (key == "--mode") {
            const string mode = value(key);
            modeArg = (mode == "B" || mode == "b")
                          ? StopMode::Tolerance
                          : StopMode::FixedSteps;
        } else if (key == "--steps") {
            stepsArg = stoi(value(key));
        } else if (key == "--dt") {
            dtArg = stod(value(key));
        } else if (key == "--setpoint") {
            setpointArg = stod(value(key));
        } else if (key == "--epsilon") {
            epsilonArg = stod(value(key));
        } else if (key == "--kp") {
            kpArg = stod(value(key));
        } else if (key == "--ki") {
            kiArg = stod(value(key));
        } else if (key == "--kd") {
            kdArg = stod(value(key));
        } else if (key == "--umin") {
            uMinArg = stod(value(key));
        } else if (key == "--umax") {
            uMaxArg = stod(value(key));
        } else if (key == "--csv") {
            csvArg = value(key);
        } else if (key == "--a") {
            aArg = stod(value(key));
        } else if (key == "--b") {
            bArg = stod(value(key));
        } else if (key == "--c") {
            cArg = stod(value(key));
        } else {
            cerr << "Неизвестный аргумент: " << key << '\n';
            printUsage();
            return 2;
        }
    }

    if (examples) {
        return runExamples(!noPlot);
    }

    if (argc == 1) {
        return runInteractive();
    }

    // Сначала берём предустановки выбранного объекта, затем применяем явные флаги CLI.
    ExperimentSpec spec = defaultExperiment(plantArg, setpointArg, modeArg);
    spec.name = "cli";
    spec.printTable = !quiet;
    if (stepsArg) spec.config.maxSteps = *stepsArg;
    if (dtArg) spec.config.dt = *dtArg;
    if (epsilonArg) spec.config.epsilon = *epsilonArg;
    if (kpArg) spec.kp = *kpArg;
    if (kiArg) spec.ki = *kiArg;
    if (kdArg) spec.kd = *kdArg;
    if (uMinArg) spec.uMin = *uMinArg;
    if (uMaxArg) spec.uMax = *uMaxArg;
    if (aArg) spec.a = *aArg;
    if (bArg) spec.b = *bArg;
    if (cArg) spec.c = *cArg;
    spec.csvPath = csvArg.empty() ? "results.csv" : csvArg;

    cout << "  СИСТЕМА АВТОМАТИЧЕСКОГО УПРАВЛЕНИЯ — ВАРИАНТ 14\n";
    cout << "  " << plantName(spec) << ", режим "
         << (spec.config.mode == StopMode::Tolerance ? "Б" : "А") << '\n';

    const SimulationSummary summary = runExperiment(spec, true);
    (void)summary;

    if (!spec.csvPath.empty()) {
        cout << "\nCSV сохранён: " << spec.csvPath << '\n';
    }
    if (!noPlot) {
        cout << "Построение графика...\n";
        runPlotScript(spec.csvPath.empty() ? "results.csv" : spec.csvPath);
    }
    return 0;
}
