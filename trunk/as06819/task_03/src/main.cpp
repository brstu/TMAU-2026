#include <array>
/**
 * @file main.cpp
 * @brief Точка входа консольного приложения САУ с дискретным ПИД-регулятором (Вариант 20, as06819).
 */

#include "loop_simulator.hpp"
#include "pid_regulator.hpp"
#include "plant_models.hpp"

#include <array>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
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
constexpr double kDefaultUmin = -100.0;
constexpr double kDefaultUmax = 100.0;

void clearInputBuffer() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

double askDouble(const std::string& prompt) {
    double val = 0.0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val && std::isfinite(val)) {
            return val;
        }
        if (std::cin.eof()) {
            throw lab03::PlantDomainError("Поток ввода закрыт пользователем.");
        }
        std::cout << "Ошибка: введите конечное вещественное число.\n";
        clearInputBuffer();
    }
}

int askIntInRange(const std::string& prompt, int minVal, int maxVal) {
    int val = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val && val >= minVal && val <= maxVal) {
            return val;
        }
        if (std::cin.eof()) {
            throw lab03::PlantDomainError("Поток ввода закрыт пользователем.");
        }
        std::cout << "Ошибка: введите целое число в диапазоне [" << minVal << "; " << maxVal << "].\n";
        clearInputBuffer();
    }
}

std::unique_ptr<lab03::IControlledPlant> createSelectedPlant(int choice) {
    if (choice == 1) {
        const double a1 = askDouble("Коэффициент a1 (например, 0.85): ");
        const double b1 = askDouble("Коэффициент b1 (например, 0.12): ");
        const double b2 = askDouble("Коэффициент b2 (например, 0.05): ");
        return std::make_unique<lab03::LinearDelayPlant110>(a1, b1, b2);
    }
    if (choice == 2) {
        const double a = askDouble("Коэффициент a (например, 0.45): ");
        const double b = askDouble("Коэффициент b (например, 12.0): ");
        return std::make_unique<lab03::NonlinearCosLogPlant24>(a, b);
    }
    const double a1 = askDouble("Коэффициент a1 (например, 0.15): ");
    const double a2 = askDouble("Коэффициент a2 (например, 0.002): ");
    const double b = askDouble("Коэффициент b (например, 0.8): ");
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

int runDemoSuite() {
    std::filesystem::create_directories("data");

    // 1. Этапы настройки регулятора (П -> ПИ -> ПИД) на дифференциальном объекте 3.8 (уставка 60 C)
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

    // 2. Разные заданные температуры (45 C, 65 C, 85 C) на модели 3.8 с настроенным ПИД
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

    // 3. Сравнение линейной модели 1.10 и нелинейной модели 2.4 + Режим Б (допуск epsilon)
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
                  << "Выберите объект управления (Plant):\n"
                  << "  1. Модель 1.10 — линейная дискретная система с запаздыванием\n"
                  << "  2. Модель 2.4  — нелинейная косинусно-логарифмическая модель\n"
                  << "  3. Модель 3.8  — дифференциальная модель теплового объекта (метод Эйлера)\n";
        const int plantChoice = askIntInRange("Номер объекта (1-3): ", 1, 3);
        auto plant = createSelectedPlant(plantChoice);

        std::cout << "\nНастройка коэффициентов ПИД-регулятора:\n";
        lab03::PidGains gains;
        gains.kp = askDouble("Коэффициент Kp: ");
        gains.ki = askDouble("Коэффициент Ki: ");
        gains.kd = askDouble("Коэффициент Kd: ");
        gains.uMin = askDouble("Нижний предел управления u_min (например, -100): ");
        gains.uMax = askDouble("Верхний предел управления u_max (например, 100): ");
        lab03::IncrementalPid pid(gains);

        std::cout << "\nВыберите режим работы симуляции:\n"
                  << "  1. Режим А — фиксированное количество шагов n\n"
                  << "  2. Режим Б — до достижения установившегося режима |e(tau)| <= epsilon\n";
        const int modeChoice = askIntInRange("Режим симуляции (1-2): ", 1, 2);

        lab03::SimulationConfig config;
        config.mode = (modeChoice == 1) ? lab03::SimulationMode::FixedSteps
                                        : lab03::SimulationMode::SteadyTolerance;
        config.setpoint = askDouble("Заданное значение температуры w: ");
        config.initialOutput = askDouble("Начальное значение температуры y0: ");
        config.timeStep = askDouble("Шаг квантования времени delta_t (> 0): ");

        if (config.mode == lab03::SimulationMode::FixedSteps) {
            config.maxSteps = askIntInRange("Количество временных шагов n (1-100000): ", 1, 100000);
        } else {
            config.tolerance = askDouble("Допустимая абсолютная ошибка epsilon (> 0): ");
            config.maxSteps = askIntInRange("Максимальный лимит шагов безопасности (10-200000): ", 10, 200000);
            config.steadyHoldSteps = 3;
        }

        lab03::ClosedLoopSimulator simulator(*plant, pid);
        const auto records = simulator.run(config);

        std::cout << "\nОбъект: " << plant->description() << '\n';
        printTrajectoryTable(records);

        const std::string csvFile = "simulation_output.csv";
        lab03::ClosedLoopSimulator::exportToCsv(csvFile, records);
        std::cout << "\nВсего выполнено шагов: " << (records.size() - 1)
                  << "\nИтоговая ошибка регулирования: " << records.back().error
                  << "\nРезультаты экспортированы в файл: " << csvFile << '\n';
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка выполнения: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
