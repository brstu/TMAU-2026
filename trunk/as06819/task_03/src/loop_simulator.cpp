/**
 * @file loop_simulator.cpp
 * @brief Реализация симуляции замкнутой САУ (Режимы А и Б) и экспорта результатов в CSV.
 */

#include "loop_simulator.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>

namespace lab03 {

namespace {

constexpr int kAbsoluteStepCap = 200000;

void validateConfig(const SimulationConfig& cfg) {
    if (!std::isfinite(cfg.setpoint) || !std::isfinite(cfg.initialOutput)) {
        throw PlantDomainError("Уставка и начальное состояние должны быть конечными числами.");
    }
    if (!std::isfinite(cfg.timeStep) || cfg.timeStep <= 0.0) {
        throw PlantDomainError("Шаг дискретизации delta_t должен быть строго положительным.");
    }
    if (cfg.maxSteps < 1 || cfg.maxSteps > kAbsoluteStepCap) {
        throw PlantDomainError("Число шагов должно находиться в диапазоне [1; 200000].");
    }
    if (cfg.mode == SimulationMode::SteadyTolerance) {
        if (!std::isfinite(cfg.tolerance) || cfg.tolerance <= 0.0) {
            throw PlantDomainError("Допуск установившегося режима epsilon должен быть > 0.");
        }
        if (cfg.steadyHoldSteps < 1) {
            throw PlantDomainError("Число тактов подтверждения установившегося режима должно быть >= 1.");
        }
    }
}

bool isSteadyReached(const SimulationConfig& cfg, double errCurr, int& consecutiveInBand) noexcept {
    if (cfg.mode != SimulationMode::SteadyTolerance) {
        return false;
    }
    if (std::abs(errCurr) <= cfg.tolerance) {
        ++consecutiveInBand;
        return consecutiveInBand >= cfg.steadyHoldSteps;
    }
    consecutiveInBand = 0;
    return false;
}

} // namespace

ClosedLoopSimulator::ClosedLoopSimulator(IControlledPlant& plant, IncrementalPid& regulator) noexcept
    : plant_(plant), regulator_(regulator) {}

std::vector<LoopRecord> ClosedLoopSimulator::run(const SimulationConfig& config) {
    validateConfig(config);

    plant_.reset(config.initialOutput);
    regulator_.reset();

    std::vector<LoopRecord> records;
    records.reserve(static_cast<std::size_t>(config.maxSteps) + 1);

    int consecutiveInBand = 0;

    for (int step = 0; step <= config.maxSteps; ++step) {
        const double yCurr = plant_.currentOutput();
        const double errCurr = config.setpoint - yCurr;
        const double uCurr = regulator_.compute(config.setpoint, yCurr, config.timeStep);

        records.push_back(LoopRecord{
            step,
            static_cast<double>(step) * config.timeStep,
            config.setpoint,
            yCurr,
            errCurr,
            uCurr
        });

        if (step == config.maxSteps || isSteadyReached(config, errCurr, consecutiveInBand)) {
            break;
        }

        plant_.step(uCurr, config.timeStep);
    }

    return records;
}

void ClosedLoopSimulator::exportToCsv(const std::string& filePath, const std::vector<LoopRecord>& records) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        throw PlantDomainError("Не удалось открыть файл для экспорта CSV: " + filePath);
    }

    out << "tau,t,w,y,e,u\n" << std::fixed << std::setprecision(8);
    for (const auto& rec : records) {
        out << rec.step << ','
            << rec.time << ','
            << rec.setpoint << ','
            << rec.output << ','
            << rec.error << ','
            << rec.control << '\n';
    }
}

} // namespace lab03
