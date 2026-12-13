/**
 * @file main.cpp
 * @brief Точка входа консольного приложения САУ с дискретным ПИД-регулятором (Вариант 20, as06819).
 */

#include "loop_simulator.hpp"
#include "pid_regulator.hpp"
#include "plant_models.hpp"

#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

constexpr int kTableColWidth = 14;

std::string trimWhitespace(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(start, end - start);
}

double askDoubleWithDefault(const std::string& prompt, double minVal, double maxVal, double defaultVal) {
    while (true) {
        std::cout << prompt << " [" << minVal << "; " << maxVal << "] (Enter = " << defaultVal << "): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            throw lab03::PlantDomainError("Поток ввода закрыт пользователем.");
        }
        const std::string clean = trimWhitespace(line);
        if (clean.empty()) {
            return defaultVal;
        }
        std::istringstream iss(clean);
        double val = 0.0;
        char extra = '\0';
        if (char extra = '\0'; (iss >> val) && !(iss >> extra) && std::isfinite(val) && val >= minVal && val <= maxVal) {
            return val;
        }
        std::cout << "Ошибка: введите вещественное число в диапазоне [" << minVal << "; " << maxVal << "] или нажмите Enter.\n";
    }
}

int askIntWithDefault(const std::string& prompt, int minVal, int maxVal, int defaultVal) {
    while (true) {
        std::cout << prompt << " [" << minVal << "; " << maxVal << "] (Enter = " << defaultVal << "): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            throw lab03::PlantDomainError("Поток ввода прерван пользователем.");
        }
        const std::string clean = trimWhitespace(line);
        if (clean.empty()) {
            return defaultVal;
        }
                std::istringstream iss(clean);
        int val = 0;
        if (char extra = '\0'; (iss >> val) && !(iss >> extra) && val >= minVal && val <= maxVal) {
            return val;
        }

        std::cout << "Ошибка: введите целое число в диапазоне [" << minVal << "; " << maxVal << "] или нажмите Enter.\n";
    }
}

std::unique_ptr<lab03::IControlledPlant> createSelectedPlant(int choice) {
    if (choice == 1) {
        const double a1 = askDoubleWithDefault("Коэффициент инерционности a1", -10.0, 10.0, 0.85);
        const double b1 = askDoubleWithDefault("Коэффициент усиления b1", -100.0, 100.0, 0.12);
        const double b2 = askDoubleWithDefault("Коэффициент запаздывания b2", -100.0, 100.0, 0.05);
        return std::make_unique<lab03::LinearDelayPlant110>(a1, b1, b2);
    }
    if (choice == 2) {
        const double a = askDoubleWithDefault("Коэффициент нелинейности a", -100.0, 100.0, 0.45);
        const double b = askDoubleWithDefault("Коэффициент усиления b", -1000.0, 1000.0, 12.0);
        return std::make_unique<lab03::NonlinearCosLogPlant24>(a, b);
    }
    const double a1 = askDoubleWithDefault("Коэффициент линейной теплоотдачи a1", 0.0, 50.0, 0.15);
    const double a2 = askDoubleWithDefault("Коэффициент квадратичного затухания a2", 0.0, 10.0, 0.002);
    const double b = askDoubleWithDefault("Коэффициент эффективности нагревателя b", 0.001, 100.0, 0.8);
    return std::make_unique<lab03::DifferentialQuadraticPlant38>(a1, a2, b);
}

void printTrajectoryTable(const std::vector<lab03::LoopRecord>& records) {
    std::cout << '\n'
              << std::left << std::setw(8) << "tau"
              << std::setw(kTableColWidth) << "t"
              << std::setw(kTableColWidth) << "w(tau)"
              << std::setw(kTableColWidth) << "y(tau)"
              << std::setw(kTableColWidth) << "e(tau)"
              << std::setw(kTableColWidth) << "u(tau)" << '\n'
              << std::string(8 + 5 * kTableColWidth, '-') << '\n'
              << std::fixed << std::setprecision(4);

    for (const auto& rec : records) {
        std::cout << std::left << std::setw(8) << rec.step
                  << std::setw(kTableColWidth) << rec.time
                  << std::setw(kTableColWidth) << rec.setpoint
                  << std::setw(kTableColWidth) << rec.output
                  << std::setw(kTableColWidth) << rec.error
                  << std::setw(kTableColWidth) << rec.control << '\n';
    }
}

void launchPlotScript(const std::string& csvFile) {
    const std::array<std::string, 3> candidates{
        "plot.py",
        "../plot.py",
        "../../plot.py"
    };
    for (const auto& script : candidates) {
               if (std::filesystem::exists(script)) {
            const std::string cmd = "python \"" + script + "\" \"" + csvFile + "\"";
            std::cout << "\nПостроение общего графика переходного процесса, ошибки и управления...\n";
            if (const int code = std::system(cmd.c_str()); code != 0) {
                std::cout << "Примечание: для просмотра графика выполните: python " << script << ' ' << csvFile << '\n';
            }
            return;
        }

    }
}

int runDemoSuite() {
    std::filesystem::create_directories("data");

    lab03::DifferentialQuadraticPlant38 thermalPlant(0.15, 0.002, 0.8, 20.0);

    struct TuningStage {
        const char* file;
        lab03::PidGains gains;
    };
    const std::array<TuningStage, 3> tuningStages{{
        {"data/tune_p.csv",   {1.2, 0.0,  0.0,  0.0, 100.0}},
        {"data/tune_pi.csv",  {1.2, 0.35, 0.0,  0.0, 100.0}},
        {"data/tune_pid.csv", {1.5, 0.45, 0.25, 0.0, 100.0}}
    }};

    for (const auto& stage : tuningStages) {
        lab03::IncrementalPid pid(stage.gains);
        lab03::ClosedLoopSimulator sim(thermalPlant, pid);
        lab03::SimulationConfig cfg;
        cfg.mode = lab03::SimulationMode::FixedSteps;
        cfg.setpoint = 60.0;
        cfg.initialOutput = 20.0;
        cfg.timeStep = 0.5;
        cfg.maxSteps = 80;
        const auto recs = sim.run(cfg);
        lab03::ClosedLoopSimulator::exportToCsv(stage.file, recs);
    }

    for (double targetTemp : {45.0, 65.0, 85.0}) {
        lab03::IncrementalPid pid({1.5, 0.45, 0.25, 0.0, 100.0});
        lab03::ClosedLoopSimulator sim(thermalPlant, pid);
        lab03::SimulationConfig cfg;
        cfg.mode = lab03::SimulationMode::FixedSteps;
        cfg.setpoint = targetTemp;
        cfg.initialOutput = 20.0;
        cfg.timeStep = 0.5;
        cfg.maxSteps = 80;
        const auto recs = sim.run(cfg);
        const std::string outName = "data/setpoint_" + std::to_string(static_cast<int>(targetTemp)) + ".csv";
        lab03::ClosedLoopSimulator::exportToCsv(outName, recs);
    }

    lab03::LinearDelayPlant110 linearPlant(0.85, 0.12, 0.05, 15.0);
    {
        lab03::IncrementalPid pid({1.1, 0.3, 0.15, -100.0, 100.0});
        lab03::ClosedLoopSimulator sim(linearPlant, pid);
        lab03::SimulationConfig cfg;
        cfg.mode = lab03::SimulationMode::SteadyTolerance;
        cfg.setpoint = 50.0;
        cfg.initialOutput = 15.0;
        cfg.timeStep = 1.0;
        cfg.maxSteps = 200;
        cfg.tolerance = 0.05;
        cfg.steadyHoldSteps = 4;
        const auto recs = sim.run(cfg);
        lab03::ClosedLoopSimulator::exportToCsv("data/model110_mode_b.csv", recs);
    }

    lab03::NonlinearCosLogPlant24 nonlinearPlant(0.45, 12.0, 10.0);
    {
        lab03::IncrementalPid pid({0.9, 0.4, 0.1, -100.0, 100.0});
        lab03::ClosedLoopSimulator sim(nonlinearPlant, pid);
        lab03::SimulationConfig cfg;
        cfg.mode = lab03::SimulationMode::FixedSteps;
        cfg.setpoint = 35.0;
        cfg.initialOutput = 10.0;
        cfg.timeStep = 1.0;
        cfg.maxSteps = 60;
        const auto recs = sim.run(cfg);
        lab03::ClosedLoopSimulator::exportToCsv("data/model24_pid.csv", recs);
    }

    std::cout << "Демонстрационные наборы CSV успешно сохранены в каталог data/.\n";
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if (argc == 2 && std::string_view(argv[1]) == "--demo-suite") {
        try {
            return runDemoSuite();
        } catch (const std::exception& ex) {
            std::cerr << "Ошибка пакетного расчёта: " << ex.what() << '\n';
            return 1;
        }
    }

    try {
        std::cout << "=== Система автоматического управления с ПИД-регулятором (Вариант 20, as06819) ===\n"
                  << "Подсказка: введите своё значение или нажмите Enter для выбора рекомендуемого.\n\n"
                  << "Выберите объект управления (Plant):\n"
                  << "  1. Модель 1.10 — линейная дискретная система с запаздыванием\n"
                  << "  2. Модель 2.4  — нелинейная косинусно-логарифмическая модель\n"
                  << "  3. Модель 3.8  — дифференциальная модель теплового объекта (метод Эйлера)\n";
        const int plantChoice = askIntWithDefault("Номер объекта", 1, 3, 3);
        auto plant = createSelectedPlant(plantChoice);

        std::cout << "\nНастройка коэффициентов ПИД-регулятора:\n";
        lab03::PidGains gains;
        gains.kp = askDoubleWithDefault("Пропорциональный коэффициент Kp", 0.0, 1000.0, 1.5);
        gains.ki = askDoubleWithDefault("Интегральный коэффициент Ki", 0.0, 1000.0, 0.45);
        gains.kd = askDoubleWithDefault("Дифференциальный коэффициент Kd", 0.0, 1000.0, 0.25);
        gains.uMin = askDoubleWithDefault("Нижний предел управления u_min", -10000.0, 0.0, 0.0);
gains.uMax = askDoubleWithDefault("Верхний предел управления u_max", gains.uMin + 0.001, 10000.0, 100.0);
lab03::IncrementalPid pid(gains);
std::cout << "\nВыберите режим работы симуляции:\n"
<< "  1. Режим А — фиксированное количество шагов n\n"
<< "  2. Режим Б — до достижения установившегося режима |e(tau)| <= epsilon\n";
const int modeChoice = askIntWithDefault("Режим симуляции", 1, 2, 1);
lab03::SimulationConfig config;
config.mode = (modeChoice == 1) ? lab03::SimulationMode::FixedSteps
: lab03::SimulationMode::SteadyTolerance;
config.setpoint = askDoubleWithDefault("Заданное значение температуры w", -500.0, 2000.0, 60.0);
config.initialOutput = askDoubleWithDefault("Начальное значение температуры y0", -500.0, 2000.0, 20.0);
config.timeStep = askDoubleWithDefault("Шаг квантования времени delta_t", 0.001, 100.0, 0.5);
if (config.mode == lab03::SimulationMode::FixedSteps) {
config.maxSteps = askIntWithDefault("Количество временных шагов n", 1, 100000, 80);
} else {
config.tolerance = askDoubleWithDefault("Допустимая абсолютная ошибка epsilon", 0.0001, 100.0, 0.05);
config.maxSteps = askIntWithDefault("Максимальный лимит шагов безопасности", 10, 200000, 200);
config.steadyHoldSteps = 3;
}
lab03::ClosedLoopSimulator simulator(*plant, pid);
const auto records = simulator.run(config);
std::cout << "\nОбъект: " << plant->description() << '\n';
printTrajectoryTable(records);
const std::string csvFile = "simulation_output.csv";
lab03::ClosedLoopSimulator::exportToCsv(csvFile, records);
std::cout << "\nВсего выполнено шагов: " << (records.size() - 1)
<< "\nИтоговая ошибка регулирования e(tau): " << records.back().error
<< "\nРезультаты экспортированы в файл: " << csvFile << '\n';
launchPlotScript(csvFile);
} catch (const std::exception& ex) {
std::cerr << "Ошибка выполнения: " << ex.what() << '\n';
return 1;
}
return 0;
}