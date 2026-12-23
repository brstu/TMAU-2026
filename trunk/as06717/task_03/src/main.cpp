#include "feedback_loop.hpp"
#include <iostream>
#include <memory>
#include <iomanip>
#include <filesystem>
#include <limits>
#include <string>
#include <cmath>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace var8_sau;
// ... дальше твой код ...
static int promptInt(const std::string& caption, int minVal, int maxVal) {
    int num = 0;
    while (true) {
        std::cout << caption;
        if (std::cin >> num && num >= minVal && num <= maxVal) return num;
        std::cout << "Error. Range [" << minVal << "; " << maxVal << "]\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

static double promptDouble(const std::string& caption) {
    double num = 0.0;
    while (true) {
        std::cout << caption;
        if (std::cin >> num && std::isfinite(num)) return num;
        std::cout << "Error: enter valid number.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
    try {
        std::cout << "Lab 3 | Variant 8\nSelect Plant:\n"
                  << "1. Model 1.8 (AR Linear)\n"
                  << "2. Model 2.10 (Tanh)\n"
                  << "3. Model 3.2 (Integrator)\n";
        int choice = promptInt("Choice: ", 1, 3);

        std::unique_ptr<IDynamicPlant> plant;
        if (choice == 1) {
            plant = std::make_unique<Plant8Model1_8>(0.8, 0.1, 1.0, 0.5, 0.0);
        } else if (choice == 2) {
            plant = std::make_unique<Plant8Model2_10>(0.8, 0.5, 0.0);
        } else {
            plant = std::make_unique<Plant8Model3_2>(2.0, 0.0);
        }

        std::cout << "\nEnter PID coefficients:\n";
        double kp = promptDouble("Kp: ");
        double ki = promptDouble("Ki: ");
        double kd = promptDouble("Kd: ");

        std::cout << "\nMode:\n1. Fixed Iterations\n2. Error Tolerance\n";
        int modeId = promptInt("Choice: ", 1, 2);

        EngineOptions opt;
        opt.rule = (modeId == 1) ? TerminationRule::FixedIterations : TerminationRule::ErrorTolerance;
        opt.setpoint = promptDouble("Setpoint w: ");
        opt.initialOutput = promptDouble("Initial y0: ");
        opt.timeStep = promptDouble("Time step dt (>0): ");

        if (opt.rule == TerminationRule::FixedIterations) {
            opt.maxIterations = promptInt("Steps n: ", 1, 200000);
        } else {
            opt.epsilon = promptDouble("Epsilon (>0): ");
            opt.maxIterations = promptInt("Max steps limit: ", 10, 200000);
            opt.confirmTicks = 3;
        }

        RegulatorCoeffs coeffs{kp, ki, kd, -100.0, 100.0};
        DiscretePidController pid(coeffs);
        FeedbackLoopEngine engine(*plant, pid);

        std::filesystem::create_directories("doc");
        auto data = engine.runLoop(opt);
        engine.saveCsv("doc/results.csv", data);

        std::cout << "\nPlant: " << plant->title() << "\n";
        std::cout << std::left << std::setw(6) << "Step" 
                  << std::setw(12) << "Time" << std::setw(12) << "Y"
                  << std::setw(12) << "U" << "\n";
        
        // Вывод первых 15 строк
        for (size_t i = 0; i < data.size() && i < 15; ++i) {
            std::cout << std::setw(6) << data[i].step
                      << std::setw(12) << std::fixed << std::setprecision(3) << data[i].t
                      << std::setw(12) << data[i].y << std::setw(12) << data[i].u << "\n";
        }
        std::cout << "...\nFull data saved to doc/results.csv\n";

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}