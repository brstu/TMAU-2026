/**
 * @file main.cpp
 * @brief Точка входа консольного приложения САУ с дискретным ПИД-регулятором (Вариант 16, as06809).
 */

#include "discrete_pid.hpp"
#include "dynamic_plants.hpp"
#include "feedback_loop.hpp"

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

constexpr int kFieldWidth = 14;

void clearBadInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

double promptDouble(const std::string& caption) {
    double num = 0.0;
    while (true) {
        std::cout << caption;
        if (std::cin >> num && std::isfinite(num)) {
            return num;
        }
        if (std::cin.eof()) {
            throw var16_sau::ModelDomainException("Ввод данных прерван.");
        }
        std::cout << "Ошибка: введите корректное конечное число.\n";
        clearBadInput();
    }
}

int promptIntRange(const std::string& caption, int minVal, int maxVal) {
    int num = 0;
    while (true) {
        std::cout << caption;
        if (std::cin >> num && num >= minVal && num <= maxVal) {
            return num;
        }
        if (std::cin.eof()) {
            throw var16_sau::ModelDomainException("Ввод данных прерван.");
        }
        std::cout << "Ошибка: введите целое число в диапазоне [" << minVal << "; " << maxVal << "].\n";
        clearBadInput();
    }
}

std::unique_ptr<var16_sau::DynamicPlantBase> makeSelectedPlant(int index) {
    if (index == 1) {
        const double a1 = promptDouble("Коэффициент a1 (например, 0.5): ");
        const double a2 = promptDouble("Коэффициент a2 (например, 0.25): ");
        const double a3 = promptDouble("Коэффициент a3 (например, 0.1): ");
        const double b = promptDouble("Коэффициент b (например, 0.15): ");
        return std::make_unique<var16_sau::ThirdOrderDelayPlant16>(a1, a2, a3, b);
    }
    if (index == 2) {
        const double a = promptDouble("Коэффициент a (например, 0.85): ");
        const double b = promptDouble("Коэффициент b (например, 0.002): ");
        return std::make_unique<var16_sau::TanhCubicPlant210>(a, b);
    }
    const double a = promptDouble("Коэффициент a (например, 0.005): ");
    return std::make_unique<var16_sau::QuadraticDecayEulerPlant34>(a);
}

void renderTable(const std::vector<var16_sau::CycleTelemetry>& data) {
    std::cout << '\n'
              << std::left << std::setw(8) << "tau"
              << std::setw(kFieldWidth) << "t"
              << std::setw(kFieldWidth) << "w(tau)"
              << std::setw(kFieldWidth) << "y(tau)"
              << std::setw(kFieldWidth) << "e(tau)"
              << std::setw(kFieldWidth) << "u(tau)" << '\n'
              << std::string(8 + 5 * kFieldWidth, '-') << '\n'
              << std::fixed << std::setprecision(4);

    for (const auto& item : data) {
        std::cout << std::left << std::setw(8) << item.stepIndex
                  << std::setw(kFieldWidth) << item.timePoint
                  << std::setw(kFieldWidth) << item.setpoint
                  << std::setw(kFieldWidth) << item.output
                  << std::setw(kFieldWidth) << item.error
                  << std::setw(kFieldWidth) << item.control << '\n';
    }
}

int runAutomatedSuite() {
    std::filesystem::create_directories("data");

    // 1. Пошаговая настройка П -> ПИ -> ПИД на линейном объекте 3-го порядка 1.6 (уставка w = 60 °C)
    var16_sau::ThirdOrderDelayPlant16 plant16(0.5, 0.25, 0.1, 0.15, 20.0);

    struct TunePhase {
        const char* csvPath;
        var16_sau::RegulatorCoeffs coeffs;
    };
    const std::array<TunePhase, 3> phases{{
        {"data/var16_p.csv",   {1.2, 0.0,  0.0,  -100.0, 100.0}},
        {"data/var16_pi.csv",  {1.2, 0.35, 0.0,  -100.0, 100.0}},
        {"data/var16_pid.csv", {1.5, 0.45, 0.25, -100.0, 100.0}}
    }};

    for (const auto& ph : phases) {
        var16_sau::DiscretePidController pid(ph.coeffs);
        var16_sau::FeedbackLoopEngine engine(plant16, pid);
        var16_sau::EngineOptions opt;
        opt.rule = var16_sau::TerminationRule::FixedIterations;
        opt.setpoint = 60.0;
        opt.initialOutput = 20.0;
        opt.timeStep = 0.5;
        opt.maxIterations = 80;
        const auto rows = engine.runLoop(opt);
        var16_sau::FeedbackLoopEngine::saveCsv(ph.csvPath, rows);
    }

    // 2. Разные заданные температуры (40 °C, 65 °C, 90 °C) с настроенным ПИД на модели 1.6
    for (double targetW : {40.0, 65.0, 90.0}) {
        var16_sau::DiscretePidController pid({1.5, 0.45, 0.25, -100.0, 100.0});
        var16_sau::FeedbackLoopEngine engine(plant16, pid);
        var16_sau::EngineOptions opt;
        opt.rule = var16_sau::TerminationRule::FixedIterations;
        opt.setpoint = targetW;
        opt.initialOutput = 20.0;
        opt.timeStep = 0.5;
        opt.maxIterations = 80;
        const auto rows = engine.runLoop(opt);
        const std::string fname = "data/var16_temp_" + std::to_string(static_cast<int>(targetW)) + ".csv";
        var16_sau::FeedbackLoopEngine::saveCsv(fname, rows);
    }

    // 3. Нелинейная модель 2.10 (Режим Б: останов по допуску |e| <= 0.05) и дифференциальная модель 3.4
       var16_sau::TanhCubicPlant210 plant210(0.85, 0.02, 10.0);
    {
               var16_sau::DiscretePidController pid({0.05, 0.04, 0.005, -20.0, 20.0});
        var16_sau::FeedbackLoopEngine engine(plant210, pid);
        var16_sau::EngineOptions opt;
        opt.rule = var16_sau::TerminationRule::ErrorTolerance;
        opt.setpoint = 35.0;
        opt.initialOutput = 10.0;
        opt.timeStep = 1.0;
        opt.maxIterations = 250;
        opt.epsilon = 0.05;
        opt.confirmTicks = 4;
        const auto rows = engine.runLoop(opt);
        var16_sau::FeedbackLoopEngine::saveCsv("data/model210_mode_b.csv", rows);
    }

    var16_sau::QuadraticDecayEulerPlant34 plant34(0.005, 15.0);
    {
        var16_sau::DiscretePidController pid({1.2, 0.4, 0.15, -50.0, 50.0});
        var16_sau::FeedbackLoopEngine engine(plant34, pid);
        var16_sau::EngineOptions opt;
        opt.rule = var16_sau::TerminationRule::FixedIterations;
        opt.setpoint = 45.0;
        opt.initialOutput = 15.0;
        opt.timeStep = 0.5;
        opt.maxIterations = 70;
        const auto rows = engine.runLoop(opt);
        var16_sau::FeedbackLoopEngine::saveCsv("data/model34_pid.csv", rows);
    }

    std::cout << "Пакетные CSV-файлы Варианта 16 успешно записаны в каталог data/.\n";
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if (argc == 2 && std::string_view(argv[1]) == "--auto-suite") {
        try {
            return runAutomatedSuite();
        } catch (const std::exception& exc) {
            std::cerr << "Ошибка пакетного расчёта: " << exc.what() << '\n';
            return 1;
        }
    }

    try {
        std::cout << "=== Система автоматического управления с ПИД-регулятором (Вариант 16, as06809) ===\n"
                  << "Выберите объект управления (Plant):\n"
                  << "  1. Модель 1.6  — линейная динамическая система 3-го порядка\n"
                  << "  2. Модель 2.10 — нелинейная модель с tanh(y) и кубическим управлением\n"
                  << "  3. Модель 3.4  — дифференциальный объект квадратичного затухания (Эйлер)\n";
        const int choice = promptIntRange("Номер объекта (1-3): ", 1, 3);
        auto plant = makeSelectedPlant(choice);

        std::cout << "\nПараметры настройки ПИД-регулятора:\n";
        var16_sau::RegulatorCoeffs coeffs;
        coeffs.kp = promptDouble("Коэффициент Kp: ");
        coeffs.ki = promptDouble("Коэффициент Ki: ");
        coeffs.kd = promptDouble("Коэффициент Kd: ");
        coeffs.minOut = promptDouble("Нижний предел управления u_min: ");
        coeffs.maxOut = promptDouble("Верхний предел управления u_max: ");
        var16_sau::DiscretePidController pid(coeffs);

        std::cout << "\nВыберите режим работы симуляции:\n"
                  << "  1. Режим А — фиксированное количество шагов n\n"
                  << "  2. Режим Б — останов при достижении точности |e(tau)| <= epsilon\n";
        const int modeId = promptIntRange("Режим симуляции (1-2): ", 1, 2);

        var16_sau::EngineOptions options;
        options.rule = (modeId == 1) ? var16_sau::TerminationRule::FixedIterations
                                     : var16_sau::TerminationRule::ErrorTolerance;
        options.setpoint = promptDouble("Заданное значение температуры w: ");
        options.initialOutput = promptDouble("Начальное состояние объекта y0: ");
        options.timeStep = promptDouble("Шаг дискретизации времени delta_t (> 0): ");

        if (options.rule == var16_sau::TerminationRule::FixedIterations) {
            options.maxIterations = promptIntRange("Количество шагов n (1-100000): ", 1, 100000);
        } else {
            options.epsilon = promptDouble("Допустимая ошибка установившегося режима epsilon (> 0): ");
            options.maxIterations = promptIntRange("Защитный предел тактов (10-200000): ", 10, 200000);
            options.confirmTicks = 3;
        }

        var16_sau::FeedbackLoopEngine engine(*plant, pid);
        const auto series = engine.runLoop(options);

        std::cout << "\nОбъект управления: " << plant->title() << '\n';
        renderTable(series);

        const std::string outCsv = "var16_simulation.csv";
        var16_sau::FeedbackLoopEngine::saveCsv(outCsv, series);
        std::cout << "\nВыполнено тактов: " << (series.size() - 1)
                  << "\nКонечная ошибка регулирования: " << series.back().error
                  << "\nДанные сохранены в файл: " << outCsv << '\n';
    } catch (const std::exception& exc) {
        std::cerr << "Ошибка выполнения: " << exc.what() << '\n';
        return 1;
    }

return 0;
}