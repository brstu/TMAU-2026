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
#include <string_view>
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
    int delay = 2;
    bool printTable = false;
};

struct CliOptions {
    bool examples = false;
    bool noPlot = false;
    bool quiet = false;
    bool help = false;
    int plant = 1;
    StopMode mode = StopMode::FixedSteps;
    double setpoint = 1.0;
    optional<int> steps;
    optional<double> dt;
    optional<double> epsilon;
    optional<double> kp;
    optional<double> ki;
    optional<double> kd;
    optional<double> uMin;
    optional<double> uMax;
    optional<double> a;
    optional<double> b;
    optional<int> delay;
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

unique_ptr<Model> makePlant(const ExperimentSpec& spec) {
    if (spec.plant == 1) {
        return make_unique<Model12Linear>(spec.a, spec.b, spec.delay);
    }
    if (spec.plant == 2) {
        return make_unique<Model24Nonlinear>(spec.a, spec.b);
    }
    return make_unique<Model36Differential>(spec.a, spec.b);
}

string plantName(const ExperimentSpec& spec) {
    if (spec.plant == 1) return "Model 1.2";
    if (spec.plant == 2) return "Model 2.4";
    return "Model 3.6";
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

void printSummary(const SimulationSummary& summary) {
    cout << "  Шагов: " << summary.steps
         << ", установилась: " << (summary.settled ? "да" : "нет")
         << ", перерегулирование: " << fixed << setprecision(2) << summary.overshootPercent << " %\n";
    cout << "  Установление (5%): "
         << (summary.settlingStep >= 0 ? to_string(summary.settlingStep) : string("не достигнуто"))
         << ", IAE: " << setprecision(6) << summary.iae
         << ", ISE: " << summary.ise
         << ", ошибка в конце: " << summary.finalError << "\n";
}

SimulationSummary runExperiment(const ExperimentSpec& spec, const string& csvPath, bool printResults) {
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
        printSummary(summary);
    }

    if (!CsvLogger::write(csvPath, rows)) {
        cerr << "Не удалось записать CSV-файл.\n";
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
        spec.kp = 0.2;
        spec.ki = 0.1;
        spec.kd = 0.05;
        spec.a = 0.8;
        spec.b = 1.0;
        spec.delay = 2;
        spec.uMin = -10.0;
        spec.uMax = 10.0;
    } else if (plant == 2) {
        spec.kp = 0.5;
        spec.ki = 0.2;
        spec.kd = 0.02;
        spec.a = 0.8;
        spec.b = 0.5;
        spec.uMin = 0.0;
        spec.uMax = 5.0;
    } else {
        spec.kp = 0.5;
        spec.ki = 0.1;
        spec.kd = 0.1;
        spec.a = -0.1;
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

    auto add = [&](string_view name, int plant, double setpoint, StopMode mode,
                   double kp, double ki, double kd) {
        ExperimentSpec spec = defaultExperiment(plant, setpoint, mode);
        spec.name = string(name);
        spec.kp = kp;
        spec.ki = ki;
        spec.kd = kd;
        experiments.push_back(spec);
    };

    add("linear_sp05", 1, 0.5, StopMode::FixedSteps, 0.2, 0.1, 0.05);
    add("linear_sp1", 1, 1.0, StopMode::FixedSteps, 0.2, 0.1, 0.05);
    add("linear_modeb", 1, 1.0, StopMode::Tolerance, 0.2, 0.1, 0.05);
    experiments.back().config.maxSteps = 300;
    add("nonlinear_sp03", 2, 0.3, StopMode::FixedSteps, 0.5, 0.2, 0.02);
    add("nonlinear_sp05", 2, 0.5, StopMode::FixedSteps, 0.5, 0.2, 0.02);
    add("diff_sp1", 3, 1.0, StopMode::FixedSteps, 0.5, 0.1, 0.1);
    add("diff_sp2", 3, 2.0, StopMode::FixedSteps, 0.5, 0.1, 0.1);
    add("diff_modeb", 3, 2.0, StopMode::Tolerance, 0.5, 0.1, 0.1);
    experiments.back().config.maxSteps = 300;

    add("tuning_p", 3, 1.0, StopMode::FixedSteps, 0.2, 0.0, 0.0);
    add("tuning_pi", 3, 1.0, StopMode::FixedSteps, 0.4, 0.1, 0.0);
    add("tuning_pid", 3, 1.0, StopMode::FixedSteps, 0.5, 0.1, 0.1);

    cout << "  ДЕМОНСТРАЦИОННЫЕ ЭКСПЕРИМЕНТЫ (ВАРИАНТ 2)\n";
    cout << "============================================================\n";
    for (const ExperimentSpec& spec : experiments) {
        cout << "Эксперимент: " << spec.name << " (" << plantName(spec) << ")\n";
        runExperiment(spec, (dataDir / (spec.name + ".csv")).string(), true);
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
         << "  as06706_task03 --examples [--no-plot]\n"
         << "  as06706_task03 --plant 1 --setpoint 1 --mode A --steps 200 --dt 0.5\n"
         << "          --kp 0.8 --ki 0.4 --kd 0.05 --umin -10 --umax 10\n"
         << "          [--no-plot]\n"
         << "  as06706_task03     (интерактивный режим)\n";
}

int runInteractive() {
    cout << "  СИСТЕМА АВТОМАТИЧЕСКОГО УПРАВЛЕНИЯ — ВАРИАНТ 2\n";
    cout << "  1. Model 1.2 — система с запаздыванием управления\n";
    cout << "  2. Model 2.4 — логарифмическое взаимодействие\n";
    cout << "  3. Model 3.6 — дифференциальное уравнение dy/dt = a*y^3 + b*u\n\n";

    const int plant = readInt("Выберите объект управления", 1, 3, 1);
    ExperimentSpec spec = defaultExperiment(plant, 1.0, StopMode::FixedSteps);
    spec.name = "interactive";
    if (plant == 1) {
        spec.delay = readInt("Задержка управления k", 1, 100, spec.delay);
    }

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
    spec.printTable = true;

    cout << "Эксперимент: interactive\n";
    runExperiment(spec, "results.csv", true);

    cout << "\nПостроение графика...\n";
    runPlotScript("results.csv");
    return 0;
}

bool parseValueOption(string_view key, string_view value, CliOptions& options) {
    const string text(value);
    if (key == "--plant") {
        options.plant = stoi(text);
    } else if (key == "--mode") {
        options.mode = (text == "B" || text == "b")
                           ? StopMode::Tolerance
                           : StopMode::FixedSteps;
    } else if (key == "--steps") {
        options.steps = stoi(text);
    } else if (key == "--dt") {
        options.dt = stod(text);
    } else if (key == "--setpoint") {
        options.setpoint = stod(text);
    } else if (key == "--epsilon") {
        options.epsilon = stod(text);
    } else if (key == "--kp") {
        options.kp = stod(text);
    } else if (key == "--ki") {
        options.ki = stod(text);
    } else if (key == "--kd") {
        options.kd = stod(text);
    } else if (key == "--umin") {
        options.uMin = stod(text);
    } else if (key == "--umax") {
        options.uMax = stod(text);
    } else if (key == "--a") {
        options.a = stod(text);
    } else if (key == "--b") {
        options.b = stod(text);
    } else if (key == "--delay") {
        options.delay = stoi(text);
    } else {
        return false;
    }
    return true;
}

bool parseArgs(int argc, char* argv[], CliOptions& options) {
    int index = 1;
    while (index < argc) {
        const string key = argv[index];
        if (key == "--examples" || key == "--demo") {
            options.examples = true;
            ++index;
            continue;
        }
        if (key == "--no-plot") {
            options.noPlot = true;
            ++index;
            continue;
        }
        if (key == "--quiet") {
            options.quiet = true;
            ++index;
            continue;
        }
        if (key == "--help") {
            options.help = true;
            ++index;
            continue;
        }
        if (index + 1 >= argc) {
            cerr << "Нет значения для " << key << '\n';
            return false;
        }
        if (!parseValueOption(key, argv[index + 1], options)) {
            cerr << "Неизвестный аргумент: " << key << '\n';
            return false;
        }
        index += 2;
    }
    return true;
}

ExperimentSpec buildSpec(const CliOptions& options) {
    ExperimentSpec spec = defaultExperiment(options.plant, options.setpoint, options.mode);
    spec.name = "cli";
    spec.printTable = !options.quiet;
    if (options.steps.has_value()) spec.config.maxSteps = *options.steps;
    if (options.dt.has_value()) spec.config.dt = *options.dt;
    if (options.epsilon.has_value()) spec.config.epsilon = *options.epsilon;
    if (options.kp.has_value()) spec.kp = *options.kp;
    if (options.ki.has_value()) spec.ki = *options.ki;
    if (options.kd.has_value()) spec.kd = *options.kd;
    if (options.uMin.has_value()) spec.uMin = *options.uMin;
    if (options.uMax.has_value()) spec.uMax = *options.uMax;
    if (options.a.has_value()) spec.a = *options.a;
    if (options.b.has_value()) spec.b = *options.b;
    if (options.delay.has_value()) spec.delay = *options.delay;
    return spec;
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

    CliOptions options;
    if (!parseArgs(argc, argv, options)) {
        printUsage();
        return 2;
    }
    if (options.help) {
        printUsage();
        return 0;
    }
    if (options.examples) {
        return runExamples(!options.noPlot);
    }
    if (argc == 1) {
        return runInteractive();
    }

    const ExperimentSpec spec = buildSpec(options);
    cout << "  СИСТЕМА АВТОМАТИЧЕСКОГО УПРАВЛЕНИЯ — ВАРИАНТ 2\n";
    cout << "  " << plantName(spec) << ", режим "
         << (spec.config.mode == StopMode::Tolerance ? "Б" : "А") << '\n';
    cout << "Эксперимент: cli (" << plantName(spec) << ")\n";

    runExperiment(spec, "results.csv", true);

    cout << "\nCSV сохранён: results.csv\n";
    if (!options.noPlot) {
        cout << "Построение графика...\n";
        runPlotScript("results.csv");
    }
    return 0;
}
