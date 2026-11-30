/**
 * @file main.cpp
 * @brief Главный модуль консольного приложения САУ с ПИД-регулятором (Вариант 17, as06802).
 */

#include "control_loop.hpp"
#include "recurrent_pid.hpp"
#include "thermal_objects.hpp"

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

constexpr int kColWidth = 14;

void flushInvalidInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

double readFiniteReal(const std::string& label) {
    double value = 0.0;
    while (true) {
        std::cout << label;
        if (std::cin >> value && std::isfinite(value)) {
            return value;
        }
        if (std::cin.eof()) {
            throw var17_pid::ObjectStateError("Поток ввода завершён.");
        }
        std::cout << "Ошибка: введите корректное конечное число.\n";
        flushInvalidInput();
    }
}

int readBoundedInteger(const std::string& label, int low, int high) {
    int value = 0;
    while (true) {
        std::cout << label;
        if (std::cin >> value && value >= low && value <= high) {
            return value;
        }
        if (std::cin.eof()) {
            throw var17_pid::ObjectStateError("Поток ввода завершён.");
        }
        std::cout << "Ошибка: допустимо целое число от " << low << " до " << high << ".\n";
        flushInvalidInput();
    }
}

std::unique_ptr<var17_pid::ThermalObjectBase> buildPlantByChoice(int choice) {
    if (choice == 1) {
        const double a = readFiniteReal("Коэффициент a (например, 0.85): ");
        const double b1 = readFiniteReal("Коэффициент b1 (например, 0.12): ");
        const double b2 = readFiniteReal("Коэффициент b2 (например, 0.06): ");
        const double b3 = readFiniteReal("Коэффициент b3 (например, 0.02): ");
        return std::make_unique<var17_pid::MultiDelayLinearPlant17>(a, b1, b2, b3);
    }
    if (choice == 2) {
        const double a = readFiniteReal("Коэффициент a (например, 0.75): ");
        const double b = readFiniteReal("Коэффициент b (например, 0.001): ");
        const double c = readFiniteReal("Коэффициент c (например, 0.25): ");
        const double d = readFiniteReal("Коэффициент d (например, 0.5): ");
        return std::make_unique<var17_pid::QuadraticSinePlant21>(a, b, c, d);
    }
    const double b = readFiniteReal("Коэффициент b (например, 1.2): ");
    return std::make_unique<var17_pid::HarmonicDriveEulerPlant35>(b);
}

void displayConsoleTable(const std::vector<var17_pid::StepSnapshot>& snapshots) {
    std::cout << '\n'
              << std::left << std::setw(8) << "tau"
              << std::setw(kColWidth) << "t"
              << std::setw(kColWidth) << "w(tau)"
              << std::setw(kColWidth) << "y(tau)"
              << std::setw(kColWidth) << "e(tau)"
              << std::setw(kColWidth) << "u(tau)" << '\n'
              << std::string(8 + 5 * kColWidth, '-') << '\n'
              << std::fixed << std::setprecision(4);

    for (const auto& row : snapshots) {
        std::cout << std::left << std::setw(8) << row.tau
                  << std::setw(kColWidth) << row.timeSec
                  << std::setw(kColWidth) << row.target
                  << std::setw(kColWidth) << row.output
                  << std::setw(kColWidth) << row.error
                  << std::setw(kColWidth) << row.control << '\n';
    }
}

int executeBatchDemo() {
    std::filesystem::create_directories("data");

    // 1. Пошаговая настройка П -> ПИ -> ПИД на модели 1.7 (уставка w = 60 °C)
    var17_pid::MultiDelayLinearPlant17 linearPlant(0.85, 0.12, 0.06, 0.02, 20.0);

    struct StageSpec {
        const char* path;
        var17_pid::ControllerTuning tuning;
    };
    const std::array<StageSpec, 3> stages{{
        {"data/stage_p.csv",   {1.2, 0.0,  0.0,  -100.0, 100.0}},
        {"data/stage_pi.csv",  {1.2, 0.35, 0.0,  -100.0, 100.0}},
        {"data/stage_pid.csv", {1.5, 0.45, 0.25, -100.0, 100.0}}
    }};

    for (const auto& st : stages) {
        var17_pid::RecurrentPidController pid(st.tuning);
        var17_pid::ControlLoopRunner runner(linearPlant, pid);
        var17_pid::LoopSettings cfg;
        cfg.mode = var17_pid::RunStopMode::FixedStepCount;
        cfg.targetValue = 60.0;
        cfg.initialOutput = 20.0;
        cfg.deltaT = 0.5;
        cfg.stepLimit = 80;
        const auto rows = runner.simulate(cfg);
        var17_pid::ControlLoopRunner::writeCsv(st.path, rows);
    }

    // 2. Работа настроенного ПИД при разных заданных температурах (40 °C, 65 °C, 90 °C)
    for (double target : {40.0, 65.0, 90.0}) {
        var17_pid::RecurrentPidController pid({1.5, 0.45, 0.25, -100.0, 100.0});
        var17_pid::ControlLoopRunner runner(linearPlant, pid);
        var17_pid::LoopSettings cfg;
        cfg.mode = var17_pid::RunStopMode::FixedStepCount;
        cfg.targetValue = target;
        cfg.initialOutput = 20.0;
        cfg.deltaT = 0.5;
        cfg.stepLimit = 80;
        const auto rows = runner.simulate(cfg);
        const std::string csvName = "data/temp_" + std::to_string(static_cast<int>(target)) + ".csv";
        var17_pid::ControlLoopRunner::writeCsv(csvName, rows);
    }

    // 3. Нелинейная модель 2.1 (Режим Б: останов по допуску |e| <= 0.05) и дифференциальная модель 3.5
    var17_pid::QuadraticSinePlant21 nonlinearPlant(0.75, 0.001, 0.25, 0.5, 15.0);
    {
        var17_pid::RecurrentPidController pid({1.1, 0.3, 0.12, -100.0, 100.0});
        var17_pid::ControlLoopRunner runner(nonlinearPlant, pid);
        var17_pid::LoopSettings cfg;
        cfg.mode = var17_pid::RunStopMode::ErrorBandSettled;
        cfg.targetValue = 45.0;
        cfg.initialOutput = 15.0;
        cfg.deltaT = 1.0;
        cfg.stepLimit = 200;
        cfg.epsilon = 0.05;
        cfg.holdTicks = 4;
        const auto rows = runner.simulate(cfg);
        var17_pid::ControlLoopRunner::writeCsv("data/model21_mode_b.csv", rows);
    }

    var17_pid::HarmonicDriveEulerPlant35 eulerPlant(1.2, 10.0);
    {
        var17_pid::RecurrentPidController pid({0.9, 0.25, 0.1, -1.5, 1.5});
        var17_pid::ControlLoopRunner runner(eulerPlant, pid);
        var17_pid::LoopSettings cfg;
        cfg.mode = var17_pid::RunStopMode::FixedStepCount;
        cfg.targetValue = 35.0;
        cfg.initialOutput = 10.0;
        cfg.deltaT = 0.5;
        cfg.stepLimit = 70;
        const auto rows = runner.simulate(cfg);
        var17_pid::ControlLoopRunner::writeCsv("data/model35_pid.csv", rows);
    }

    std::cout << "Пакетные CSV-файлы сохранены в каталог data/.\n";
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if (argc == 2 && std::string_view(argv[1]) == "--batch-demo") {
        try {
            return executeBatchDemo();
        } catch (const std::exception& exc) {
            std::cerr << "Ошибка пакетного моделирования: " << exc.what() << '\n';
            return 1;
        }
    }

    try {
        std::cout << "=== Замкнутая САУ с дискретным ПИД-регулятором (Вариант 17, as06802) ===\n"
                  << "Выберите объект управления (Plant):\n"
                  << "  1. Модель 1.7 — линейная система с многошаговой историей управления\n"
                  << "  2. Модель 2.1 — нелинейная модель с квадратичной связью и синусом\n"
                  << "  3. Модель 3.5 — дифференциальный объект с гармоническим приводом (Эйлер)\n";
        const int plantId = readBoundedInteger("Номер модели объекта (1-3): ", 1, 3);
        auto object = buildPlantByChoice(plantId);

        std::cout << "\nПараметры настройки ПИД-регулятора:\n";
        var17_pid::ControllerTuning tuning;
        tuning.kp = readFiniteReal("Коэффициент Kp: ");
        tuning.ki = readFiniteReal("Коэффициент Ki: ");
        tuning.kd = readFiniteReal("Коэффициент Kd: ");
        tuning.lowerLimit = readFiniteReal("Нижний предел сигнала управления u_min: ");
        tuning.upperLimit = readFiniteReal("Верхний предел сигнала управления u_max: ");
        var17_pid::RecurrentPidController controller(tuning);

        std::cout << "\nРежим завершения расчёта:\n"
                  << "  1. Режим А — фиксированное число шагов n\n"
                  << "  2. Режим Б — останов при достижении точности |e(tau)| <= epsilon\n";
        const int stopMode = readBoundedInteger("Выберите режим (1-2): ", 1, 2);

        var17_pid::LoopSettings settings;
        settings.mode = (stopMode == 1) ? var17_pid::RunStopMode::FixedStepCount
                                        : var17_pid::RunStopMode::ErrorBandSettled;
        settings.targetValue = readFiniteReal("Заданное значение температуры w: ");
        settings.initialOutput = readFiniteReal("Начальное состояние объекта y0: ");
        settings.deltaT = readFiniteReal("Шаг дискретизации времени delta_t (> 0): ");

        if (settings.mode == var17_pid::RunStopMode::FixedStepCount) {
            settings.stepLimit = readBoundedInteger("Количество шагов n (1-100000): ", 1, 100000);
        } else {
            settings.epsilon = readFiniteReal("Допустимая ошибка установившегося режима epsilon (> 0): ");
            settings.stepLimit = readBoundedInteger("Защитный предел числа тактов (10-200000): ", 10, 200000);
            settings.holdTicks = 3;
        }

        var17_pid::ControlLoopRunner runner(*object, controller);
        const auto snapshots = runner.simulate(settings);

        std::cout << "\nОбъект управления: " << object->name() << '\n';
        displayConsoleTable(snapshots);

        const std::string csvPath = "pid_trajectory.csv";
        var17_pid::ControlLoopRunner::writeCsv(csvPath, snapshots);
        std::cout << "\nВыполнено шагов: " << (snapshots.size() - 1)
                  << "\nКонечная ошибка регулирования: " << snapshots.back().error
                  << "\nТаблица сохранена в файл: " << csvPath << '\n';
    } catch (const std::exception& exc) {
    std::cerr << "Ошибка выполнения: " << exc.what() << '\n';
    return 1;
    }
    return 0;
    }