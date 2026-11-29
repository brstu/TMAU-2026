#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "CsvLogger.h"
#include "PidController.h"
#include "Plants.h"
#include "Simulation.h"

namespace {

void printTable(const SimulationResult& result, std::size_t limit = 15) {
    std::cout << std::setw(6) << "tau" << std::setw(12) << "setpoint" << std::setw(14) << "y"
              << std::setw(14) << "u" << std::setw(14) << "error" << '\n';
    std::cout << std::string(60, '-') << '\n';

    std::cout << std::fixed << std::setprecision(4);
    const std::size_t total = result.samples.size();
    for (std::size_t i = 0; i < total; ++i) {
        if (limit != 0 && total > limit && i >= limit / 2 && i < total - limit / 2) {
            if (i == limit / 2) {
                std::cout << "   ... (строки пропущены) ...\n";
            }
            continue;
        }
        const ControlSample& sample = result.samples[i];
        std::cout << std::setw(6) << sample.tau << std::setw(12) << sample.setpoint
                  << std::setw(14) << sample.y << std::setw(14) << sample.u << std::setw(14)
                  << sample.error << '\n';
    }
}

void printSummary(const std::string& title, const SimulationResult& result) {
    std::cout << "\n[" << title << "] шагов: " << result.samples.size()
              << ", установившийся режим: " << (result.settled ? "да" : "нет")
              << ", перерегулирование: " << std::fixed << std::setprecision(2)
              << result.overshoot << " %, ошибка в конце: " << std::setprecision(5)
              << result.finalError << '\n';
}

struct Scenario {
    std::string fileName;
    std::string title;
    double setpoint;
    PidGains gains;
    bool stopWhenSettled;
    std::size_t steps;
    double epsilon;
    int plantKind;
    double uMin;
    double uMax;
};

std::unique_ptr<IPlant> makePlant(int kind) {
    switch (kind) {
    case 1:
        return std::make_unique<LinearPlant>(0.6, -0.25, 0.4, 0.15);
    case 2:
        return std::make_unique<SaturationPlant>(0.7, 1.0, -2.0, 2.0);
    default:
        return std::make_unique<CubicPlant>(-0.05, 0.8, 0.1);
    }
}

void runScenario(const Scenario& scenario) {
    std::unique_ptr<IPlant> plant = makePlant(scenario.plantKind);

    SimulationConfig config;
    config.setpoint = scenario.setpoint;
    config.maxSteps = scenario.steps;
    config.stopWhenSettled = scenario.stopWhenSettled;
    config.epsilon = scenario.epsilon;

    PidController pid(scenario.gains, 1.0, -10.0, 10.0);
    const SimulationResult result = Simulation::run(*plant, pid, config);

    std::cout << "\n===== " << scenario.title << " (" << plant->name() << ") =====\n";
    printTable(result);
    printSummary(scenario.title, result);

    if (CsvLogger::save(scenario.fileName, result.samples)) {
        std::cout << "Протокол сохранён: " << scenario.fileName << '\n';
    } else {
        std::cerr << "Не удалось записать " << scenario.fileName << '\n';
    }
}

int runDemo() {
    std::cout << "Демонстрационный прогон: графики для отчёта\n";

    const std::vector<Scenario> scenarios{
        {"linear_setpoint_1.csv", "Линейный объект, y* = 1.0", 1.0,
         PidGains{0.8, 0.6, 0.1}, false, 120, 1e-3, 1, -10.0, 10.0},
        {"linear_setpoint_2.csv", "Линейный объект, y* = 2.0", 2.0,
         PidGains{0.8, 0.6, 0.1}, false, 120, 1e-3, 1, -10.0, 10.0},
        {"linear_mode_b.csv", "Линейный объект, режим Б (|e| <= 0.001)", 2.0,
         PidGains{0.8, 0.6, 0.1}, true, 500, 1e-3, 1, -10.0, 10.0},
        {"saturation_setpoint_1.csv", "Нелинейный объект, y* = 1.0", 1.0,
         PidGains{0.5, 0.25, 0.0}, false, 120, 1e-3, 2, -2.0, 2.0},
        {"cubic_setpoint_1.csv", "Объект с кубической динамикой, y* = 1.0", 1.0,
         PidGains{2.5, 1.2, 0.0}, false, 120, 1e-3, 3, -10.0, 10.0},
        {"linear_kp_low.csv", "Линейный объект, Kp = 0.3, Ki = 0 (медленно)", 2.0,
         PidGains{0.3, 0.0, 0.0}, false, 120, 1e-3, 1, -10.0, 10.0},
        {"linear_kp_high.csv", "Линейный объект, Kp = 6, Ki = 2 (колебания)", 2.0,
         PidGains{6.0, 2.0, 0.0}, false, 120, 1e-3, 1, -10.0, 10.0},
    };

    for (const Scenario& scenario : scenarios) {
        runScenario(scenario);
    }

    std::cout << "\nГотово. Постройте графики: python tools/plot_results.py\n";
    return 0;
}

std::string readLine(const std::string& prompt, const std::string& fallback) {
    std::cout << prompt << " [" << fallback << "]: ";
    std::string line;
    if (!std::getline(std::cin, line) || line.empty()) {
        return fallback;
    }
    return line;
}

/// Разобрать число с плавающей точкой без исключений.
std::optional<double> parseDouble(const std::string& text) {
    if (text.empty()) {
        return std::nullopt;
    }

    errno = 0;
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (errno == ERANGE || end == text.c_str() || *end != '\0') {
        return std::nullopt;
    }

    return value;
}

/// Разобрать целое число без исключений.
std::optional<long long> parseInteger(const std::string& text) {
    if (text.empty()) {
        return std::nullopt;
    }

    errno = 0;
    char* end = nullptr;
    const long long value = std::strtoll(text.c_str(), &end, 10);
    if (errno == ERANGE || end == text.c_str() || *end != '\0') {
        return std::nullopt;
    }

    return value;
}

double readDouble(const std::string& prompt, double fallback) {
    const std::string line = readLine(prompt, std::to_string(fallback));
    if (const auto value = parseDouble(line); value.has_value()) {
        return *value;
    }
    std::cout << "Некорректное число, использую " << fallback << '\n';
    return fallback;
}

int readInt(const std::string& prompt, int fallback, int low, int high) {
    const std::string line = readLine(prompt, std::to_string(fallback));
    if (const auto value = parseInteger(line); value && *value >= low && *value <= high) {
        return static_cast<int>(*value);
    }
    std::cout << "Некорректный выбор, использую " << fallback << '\n';
    return fallback;
}

int runInteractive() {
    const int plantKind = readInt(
        "Объект: 1 - линейный (1.8), 2 - с насыщением, 3 - кубическая динамика", 1, 1, 3);

    const std::unique_ptr<IPlant> plant = makePlant(plantKind);

    PidGains gains;
    gains.kp = readDouble("Kp", 0.8);
    gains.ki = readDouble("Ki", 0.6);
    gains.kd = readDouble("Kd", 0.1);

    SimulationConfig config;
    config.setpoint = readDouble("Заданное значение y*", 1.0);
    config.initialOutput = readDouble("Начальное значение y0", 0.0);

    if (const int mode = readInt("Режим: 1 - фиксированное n, 2 - до |e| <= eps", 1, 1, 2);
        mode == 1) {
        config.maxSteps = static_cast<std::size_t>(readInt("Число шагов n", 100, 1, 100000));
    } else {
        config.stopWhenSettled = true;
        config.maxSteps = 5000;
        config.epsilon = readDouble("Порог epsilon", 1e-3);
    }

    PidController pid(gains, 1.0, -10.0, 10.0);
    const SimulationResult result = Simulation::run(*plant, pid, config);

    std::cout << "\n===== " << plant->name() << " =====\n";
    printTable(result);
    printSummary("Результат", result);

    if (const std::string path = "result_control.csv"; CsvLogger::save(path, result.samples)) {
        std::cout << "Протокол сохранён: " << path << '\n';
    }

    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--demo") {
        return runDemo();
    }

    std::cout << "====================================================\n"
                 "  Лабораторная работа №3: ПИД-регулятор            \n"
                 "  (режимы A/B, тесты, Doxygen, визуализация)       \n"
                 "====================================================\n\n";

    return runInteractive();
}
