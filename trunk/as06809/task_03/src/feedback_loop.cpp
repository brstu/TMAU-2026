/**
 * @file feedback_loop.cpp
 * @brief Реализация моделирования замкнутой САУ (Режимы А и Б) и сохранения CSV.
 */

#include "feedback_loop.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>

namespace var16_sau {

namespace {

constexpr int kHardIterationCap = 200000;

void checkOptions(const EngineOptions& opt) {
    if (!std::isfinite(opt.setpoint) || !std::isfinite(opt.initialOutput)) {
        throw ModelDomainException("Уставка и начальное значение должны быть конечными числами.");
    }
    if (!std::isfinite(opt.timeStep) || opt.timeStep <= 0.0) {
        throw ModelDomainException("Шаг квантования delta_t должен быть строго положительным.");
    }
    if (opt.maxIterations < 1 || opt.maxIterations > kHardIterationCap) {
        throw ModelDomainException("Число тактов должно находиться в диапазоне [1; 200000].");
    }
    if (opt.rule == TerminationRule::ErrorTolerance) {
        if (!std::isfinite(opt.epsilon) || opt.epsilon <= 0.0) {
            throw ModelDomainException("Допуск установившегося режима epsilon должен быть > 0.");
        }
        if (opt.confirmTicks < 1) {
            throw ModelDomainException("Число тактов подтверждения установившегося режима должно быть >= 1.");
        }
    }
}

bool reachedSteadyZone(const EngineOptions& opt, double errorVal, int& streakCount) noexcept {
    if (opt.rule != TerminationRule::ErrorTolerance) {
        return false;
    }
    if (std::abs(errorVal) <= opt.epsilon) {
        ++streakCount;
        return streakCount >= opt.confirmTicks;
    }
    streakCount = 0;
    return false;
}

} // namespace

FeedbackLoopEngine::FeedbackLoopEngine(DynamicPlantBase& plant, DiscretePidController& pid) noexcept
    : plant_(plant), pid_(pid) {}

std::vector<CycleTelemetry> FeedbackLoopEngine::runLoop(const EngineOptions& options) {
    checkOptions(options);

    plant_.resetState(options.initialOutput);
    pid_.resetMemory();

    std::vector<CycleTelemetry> series;
    series.reserve(static_cast<std::size_t>(options.maxIterations) + 1);

    int streakCount = 0;

    for (int tau = 0; tau <= options.maxIterations; ++tau) {
        const double yCurr = plant_.output();
        const double errCurr = options.setpoint - yCurr;
        const double uCurr = pid_.evaluate(options.setpoint, yCurr, options.timeStep);

        series.push_back(CycleTelemetry{
            tau,
            static_cast<double>(tau) * options.timeStep,
            options.setpoint,
            yCurr,
            errCurr,
            uCurr
        });

        if (tau == options.maxIterations || reachedSteadyZone(options, errCurr, streakCount)) {
            break;
        }

        plant_.stepForward(uCurr, options.timeStep);
    }

    return series;
}

void FeedbackLoopEngine::saveCsv(const std::string& path, const std::vector<CycleTelemetry>& data) {
    std::ofstream stream(path);
    if (!stream.is_open()) {
        throw ModelDomainException("Не удалось открыть файл для экспорта CSV: " + path);
    }

    stream << "tau,t,w,y,e,u\n" << std::fixed << std::setprecision(8);
    for (const auto& entry : data) {
        stream << entry.stepIndex << ','
               << entry.timePoint << ','
               << entry.setpoint << ','
               << entry.output << ','
               << entry.error << ','
               << entry.control << '\n';
    }
}

} // namespace var16_sau
