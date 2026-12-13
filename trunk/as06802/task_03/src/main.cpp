/**
 * @file main.cpp
 * @brief Главный модуль консольного приложения САУ с ПИД-регулятором (Вариант 17, as06802).
 */

#include "control_loop.hpp"
#include "recurrent_pid.hpp"
#include "thermal_objects.hpp"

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

constexpr int kColWidth = 14;

std::string trimLine(const std::string& input) {
    std::size_t first = 0;
    while (first < input.size() && std::isspace(static_cast<unsigned char>(input[first])) != 0) {
        ++first;
    }
    std::size_t last = input.size();
    while (last > first && std::isspace(static_cast<unsigned char>(input[last - 1])) != 0) {
        --last;
    }
    return input.substr(first, last - first);
}

double readRealDefault(const std::string& label, double low, double high, double defaultVal) {
    while (true) {
        std::cout << label << " [" << low << "; " << high << "] (Enter = " << defaultVal << "): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            throw var17_pid::ObjectStateError("Поток ввода завершён.");
        }
        const std::string clean = trimLine(line);
        if (clean.empty()) {
            return defaultVal;
        }
        std::istringstream iss(clean);
        double value = 0.0;
        char extra = '\0';
        if ((iss >> value) && !(iss >> extra) && std::isfinite(value) && value >= low && value <= high) {
            return value;
        }
        std::cout << "Ошибка: введите вещественное число в диапазоне [" << low << "; " << high << "] или нажмите Enter.\n";
    }
}

int readIntDefault(const std::string& label, int low, int high, int defaultVal) {
    while (true) {
        std::cout << label << " [" << low << "; " << high << "] (Enter = " << defaultVal << "): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            throw var17_pid::ObjectStateError("Поток ввода завершён.");
        }
        const std::string clean = trimLine(line);
        if (clean.empty()) {
            return defaultVal;
        }
        std::istringstream iss(clean);
        int value = 0;
        char extra = '\0';
        if ((iss >> value) && !(iss >> extra) && value >= low && value <= high) {
            return value;
        }
        std::cout << "Ошибка: допустимо целое число от " << low << " до " << high << " или нажатие Enter.\n";
    }
}

std::unique_ptr<var17_pid::ThermalObjectBase> buildPlantByChoice(int choice) {
    if (choice == 1) {
        const double a = readRealDefault("Коэффициент инерционности a", -10.0, 10.0, 0.85);
        const double b1 = readRealDefault("Коэффициент усиления b1", -100.0, 100.0, 0.12);
        const double b2 = readRealDefault("Коэффициент запаздывания b2", -100.0, 100.0, 0.06);
        const double b3 = readRealDefault("Коэффициент запаздывания b3", -100.0, 100.0, 0.02);
        return std::make_unique<var17_pid::MultiDelayLinearPlant17>(a, b1, b2, b3);
    }
    if (choice == 2) {
        const double a = readRealDefault("Коэффициент линейного звена a", -100.0, 100.0, 0.75);
        const double b = readRealDefault("Коэффициент квадратичной связи b", -10.0, 10.0, 0.001);
        const double c = readRealDefault("Коэффициент прямого управления c", -100.0, 100.0, 0.25);
        const double d = readRealDefault("Коэффициент гармонического входа d", -100.0, 100.0, 0.5);
        return std::make_unique<var17_pid::QuadraticSinePlant21>(a, b, c, d);
    }
    const double b = readRealDefault("Коэффициент интенсивности b", -100.0, 100.0, 1.2);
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

void showCombinedChart(const std::string& csvPath) {
    const std::array<std::string, 3> candidates{
        "plot.py",
        "../plot.py",
        "../../plot.py"
    };
    for (const auto& script : candidates) {
        if (std::filesystem::exists(script)) {
            const std::string cmd = "python \"" + script + "\" \"" + csvPath + "\"";
            std::cout << "\nПостроение общего графика переходного процесса, ошибки и управления...\n";
            const int exitCode = std::system(cmd.c_str());
            if (exitCode != 0) {
                std::cout << "Примечание: для построения графика выполните: python " << script << ' ' << csvPath << '\n';
            }
            return;
        }
    }
}

int executeBatchDemo() {
    std::filesystem::create_directories("data");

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
                  << "Подсказка: введите своё значение или нажмите Enter для выбора рекомендуемого.\n\n"
                  << "Выберите объект управления (Plant):\n"
                  << "  1. Модель 1.7 — линейная система с многошаговой историей управления\n"
                  << "  2. Модель 2.1 — нелинейная модель с квадратичной связью и синусом\n"
                  << "  3. Модель 3.5 — дифференциальный объект с гармоническим приводом (Эйлер)\n";
        const int plantId = readIntDefault("Номер модели объекта", 1, 3, 1);
        auto object = buildPlantByChoice(plantId);

        std::cout << "\nПараметры настройки ПИД-регулятора:\n";
        var17_pid::ControllerTuning tuning;
        tuning.kp = readRealDefault("Пропорциональный коэффициент Kp", 0.0, 1000.0, 1.5);
        tuning.ki = readRealDefault("Интегральный коэффициент Ki", 0.0, 1000.0, 0.45);
        tuning.kd = readRealDefault("Дифференциальный коэффициент Kd", 0.0, 1000.0, 0.25);
tuning.lowerLimit = readRealDefault("Нижний предел сигнала управления u_min", -10000.0, 0.0, -100.0);
tuning.upperLimit = readRealDefault("Верхний предел сигнала управления u_max", tuning.lowerLimit + 0.001, 10000.0, 100.0);
var17_pid::RecurrentPidController controller(tuning);
std::cout << "\nРежим завершения расчёта:\n"
<< "  1. Режим А — фиксированное число шагов n\n"
<< "  2. Режим Б — останов при достижении точности |e(tau)| <= epsilon\n";
const int stopMode = readIntDefault("Выберите режим", 1, 2, 1);
var17_pid::LoopSettings settings;
settings.mode = (stopMode == 1) ? var17_pid::RunStopMode::FixedStepCount
: var17_pid::RunStopMode::ErrorBandSettled;
settings.targetValue = readRealDefault("Заданное значение температуры w", -500.0, 2000.0, 60.0);
settings.initialOutput = readRealDefault("Начальное состояние объекта y0", -500.0, 2000.0, 20.0);
settings.deltaT = readRealDefault("Шаг дискретизации времени delta_t", 0.001, 100.0, 0.5);
if (settings.mode == var17_pid::RunStopMode::FixedStepCount) {
settings.stepLimit = readIntDefault("Количество шагов n", 1, 100000, 80);
} else {
settings.epsilon = readRealDefault("Допустимая ошибка установившегося режима epsilon", 0.0001, 100.0, 0.05);
settings.stepLimit = readIntDefault("Защитный предел числа тактов", 10, 200000, 200);
settings.holdTicks = 3;
}
var17_pid::ControlLoopRunner runner(*object, controller);
const auto snapshots = runner.simulate(settings);
std::cout << "\nОбъект управления: " << object->name() << '\n';
displayConsoleTable(snapshots);
const std::string csvPath = "pid_trajectory.csv";
var17_pid::ControlLoopRunner::writeCsv(csvPath, snapshots);
std::cout << "\nВыполнено шагов: " << (snapshots.size() - 1)
<< "\nКонечная ошибка регулирования e(tau): " << snapshots.back().error
<< "\nТаблица сохранена в файл: " << csvPath << '\n';
showCombinedChart(csvPath);
} catch (const std::exception& exc) {
std::cerr << "Ошибка выполнения: " << exc.what() << '\n';
return 1;
}
return 0;
}