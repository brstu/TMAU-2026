#include <cmath>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include "discrete_pid.hpp"
#include "dynamic_plants.hpp"
#include "feedback_loop.hpp"

using namespace var8_sau;

static double promptDouble(const std::string& msg) {
    double num = 0.0;
    std::cout << msg;
    while (true) {
        if (std::cin >> num && std::isfinite(num)) return num;
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "Ошибка ввода, повторите: ";
    }
}

int main() {
    std::cout << "TMAU-2026 | Лабораторная работа №3 | Вариант 8\n";

    const auto plantChoice = static_cast<int>(
        promptDouble("Модель (1 - Model1_8, 2 - Model2_10, 3 - Model3_2): "));

    std::unique_ptr<IDynamicPlant> plant;
    if (plantChoice == 1) {
        double a1 = promptDouble("  a1 = ");
        double a2 = promptDouble("  a2 = ");
        double b1 = promptDouble("  b1 = ");
        double b2 = promptDouble("  b2 = ");
        plant = std::make_unique<Plant8Model1_8>(a1, a2, b1, b2);
    } else if (plantChoice == 2) {
        double alpha = promptDouble("  alpha = ");
        double beta = promptDouble("  beta  = ");
        plant = std::make_unique<Plant8Model2_10>(alpha, beta);
    } else if (plantChoice == 3) {
        double beta = promptDouble("  beta = ");
        plant = std::make_unique<Plant8Model3_2>(beta);
    } else {
        std::cout << "Нет такой модели.\n";
        return 1;
    }

    RegulatorCoeffs coeffs;
    coeffs.kp = promptDouble("  kp = ");
    coeffs.ki = promptDouble("  ki = ");
    coeffs.kd = promptDouble("  kd = ");
    coeffs.minOut = promptDouble("  minOut = ");
    coeffs.maxOut = promptDouble("  maxOut = ");

    DiscretePidController pid(coeffs);

    EngineOptions opts;
    opts.setpoint = promptDouble("  setpoint w = ");
    opts.initialOutput = promptDouble("  y0 = ");
    opts.timeStep = promptDouble("  dt = ");
    opts.maxIterations = static_cast<int>(promptDouble("  maxIterations = "));

    FeedbackLoopEngine engine(*plant, pid);
    auto data = engine.runLoop(opts);

    std::cout << "\nPlant: " << plant->name() << "\n";
    std::cout << std::setw(6) << "step"
              << std::setw(14) << "y"
              << std::setw(14) << "e"
              << std::setw(14) << "u" << "\n";
    std::cout << std::fixed << std::setprecision(6);
    for (const auto& row : data) {
        std::cout << std::setw(6) << row.step
                  << std::setw(14) << row.y
                  << std::setw(14) << row.e
                  << std::setw(14) << row.u << "\n";
    }

    FeedbackLoopEngine::saveCsv("telemetry.csv", data);
    std::cout << "\nСохранено в telemetry.csv\n";
    return 0;
}
