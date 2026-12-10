/**
 * @file simulator.cpp
 * @brief Реализация симуляции замкнутой САУ (Режимы А и Б) и экспорта результатов в CSV.
 */

#include "simulator.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>

Simulator::Simulator(IPlant& plant, PidRegulator& regulator)
    : plant_(plant), regulator_(regulator) {}

std::vector<LoopRecord> Simulator::run(const SimulationConfig& config) {
    // Инициализация начальных состояний
    plant_.reset(config.initialOutput);
    regulator_.reset();
    steadyStateReached_ = false;

    const int maxSteps = std::max(0, config.maxSteps);
    const int holdSteps = std::max(1, config.steadyHoldSteps);

    std::vector<LoopRecord> records;
    records.reserve(static_cast<size_t>(maxSteps) + 1);

    int consecutiveInBand = 0;

    for (int step = 0; step <= maxSteps; ++step) {
        const double y = plant_.getOutput();
        const double e = config.setpoint - y;
        const double u = regulator_.compute(config.setpoint, y);

        records.push_back({step, step * config.dt, config.setpoint, y, e, u});

        // Проверка достижения установившегося режима (Режим Б)
        if (config.mode == SimulationMode::SteadyTolerance) {
            if (std::abs(e) <= config.tolerance) {
                ++consecutiveInBand;
                if (consecutiveInBand >= holdSteps) {
                    steadyStateReached_ = true;
                    break;
                }
            } else {
                consecutiveInBand = 0;
            }
        }

        if (step < maxSteps) {
            plant_.step(u, config.dt);
        }
    }

    return records;
}

bool Simulator::exportToCsv(const std::string& filePath,
                            const std::vector<LoopRecord>& records) {
    // Открытие файла для записи
    std::ofstream out(filePath);
    if (!out.is_open()) {
        return false;
    }

    out << "step,time,setpoint,output,error,control\n";
    out << std::fixed << std::setprecision(6);

    for (const auto& rec : records) {
        out << rec.step << ","
            << rec.time << ","
            << rec.setpoint << ","
            << rec.output << ","
            << rec.error << ","
            << rec.control << "\n";
    }

    return static_cast<bool>(out);
}
