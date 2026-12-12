/**
 * @file ControlLoopEngine.cpp
 * @brief Реализация движка замкнутой САУ (Режим А и Режим Б).
 */

#include "ControlLoopEngine.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <string>

namespace tmau::as06811 {

namespace {

void validateLoopSettings(const LoopSettings& settings) {
    if (!std::isfinite(settings.targetLevel)) {
        throw std::invalid_argument("Заданная уставка должна быть конечным числом.");
    }
    if (settings.criterion == StopCriterion::ByCount) {
        if (settings.totalSteps <= 0) {
            throw std::invalid_argument("Число шагов в Режиме А должно быть > 0.");
        }
        return;
    }
    if (!std::isfinite(settings.epsilon) || settings.epsilon <= 0.0) {
        throw std::invalid_argument("Допуск точности epsilon должен быть > 0.");
    }
    if (settings.holdWindow <= 0 || settings.safetyLimit <= 0) {
        throw std::invalid_argument("Окно стабилизации и лимит шагов должны быть > 0.");
    }
}

std::string cleanSlugToken(std::string_view raw) {
    std::string safe;
    safe.reserve(raw.size());
    for (const unsigned char ch : raw) {
        if (ch >= 0x20U && ch != 0x7FU && ch != ',' && ch != '"') {
            safe.push_back(static_cast<char>(ch));
        }
    }
    return safe.empty() ? "Plant" : safe;
}

bool advanceSettleCounter(const LoopSettings& settings, double absErr, int& streak) {
    if (settings.criterion != StopCriterion::ByAccuracy) {
        return false;
    }
    if (absErr <= settings.epsilon) {
        ++streak;
        return streak >= settings.holdWindow;
    }
    streak = 0;
    return false;
}

LoopSummary buildSummary(
    const std::vector<TraceSample>& samples,
    double finalTarget,
    bool settled
) {
    LoopSummary summary;
    summary.settled = settled;
    if (samples.empty()) {
        return summary;
    }

    double peakOutput = samples.front().plantOutput;
    for (const auto& row : samples) {
        if (row.plantOutput > peakOutput) {
            peakOutput = row.plantOutput;
        }
        summary.integralAbsError += std::abs(row.errorValue);
        if (const double absCtrl = std::abs(row.controlSignal); absCtrl > summary.peakControl) {
            summary.peakControl = absCtrl;
        }
        if (row.saturated) {
            ++summary.clampCount;
        }
    }

    summary.residualError = samples.back().errorValue;
    if (std::abs(finalTarget) > 1.0e-9 && peakOutput > finalTarget) {
        summary.overshootPct = ((peakOutput - finalTarget) / std::abs(finalTarget)) * 100.0;
    }
    return summary;
}

} // namespace

LoopTrace ControlLoopEngine::execute(IPlant& plant, DiscretePid& pid, const LoopSettings& settings) {
    validateLoopSettings(settings);
    const int plannedCount = (settings.criterion == StopCriterion::ByCount)
        ? settings.totalSteps
        : settings.safetyLimit;
    const std::vector<double> flatSchedule(static_cast<std::size_t>(plannedCount), settings.targetLevel);
    return executeSchedule(plant, pid, settings, flatSchedule);
}

LoopTrace ControlLoopEngine::executeSchedule(
    IPlant& plant,
    DiscretePid& pid,
    const LoopSettings& settings,
    const std::vector<double>& schedule
) {
    validateLoopSettings(settings);
    if (schedule.empty()) {
        throw std::invalid_argument("Расписание уставок не может быть пустым.");
    }

    plant.restart();
    pid.clearState();

    const int maxTicks = (settings.criterion == StopCriterion::ByCount)
        ? std::min(settings.totalSteps, static_cast<int>(schedule.size()))
        : settings.safetyLimit;
    const double dt = pid.settings().dt;

    LoopTrace trace;
    trace.samples.reserve(static_cast<std::size_t>(std::min(maxTicks, 4096)));

    double currentY = 0.0;
    double finalTarget = schedule.front();
    int streak = 0;
    bool settled = (settings.criterion == StopCriterion::ByCount);

    for (int idx = 0; idx < maxTicks; ++idx) {
        const std::size_t schedIdx = std::min(static_cast<std::size_t>(idx), schedule.size() - 1U);
        const double target = schedule[schedIdx];
        finalTarget = target;

        const ControlTick tick = pid.evaluate(target, currentY);
        const double nextY = plant.advance(tick.signal);
        if (!std::isfinite(nextY) || std::abs(nextY) > kStabilityCap) {
            throw LoopDivergenceError("Выход объекта превысил предел устойчивости.");
        }

        const double postErr = target - nextY;
        TraceSample sample;
        sample.tickIndex = idx + 1;
        sample.elapsed = static_cast<double>(idx) * dt;
        sample.target = target;
        sample.plantOutput = nextY;
        sample.errorValue = postErr;
        sample.controlSignal = tick.signal;
        sample.saturated = tick.clamped;
        trace.samples.push_back(sample);

        currentY = nextY;

        if (advanceSettleCounter(settings, std::abs(postErr), streak)) {
            settled = true;
            break;
        }
    }

    trace.summary = buildSummary(trace.samples, finalTarget, settled);
    return trace;
}

void ControlLoopEngine::exportCsvFile(
    std::ostream& stream,
    const LoopTrace& trace,
    std::string_view plantSlug
) {
    const std::string tag = cleanSlugToken(plantSlug);
    stream << "# plant=" << tag << '\n';
    stream << "step,time,setpoint,output,error,control,saturated\n";
    stream << std::fixed << std::setprecision(6);
    for (const auto& row : trace.samples) {
        stream << row.tickIndex << ','
               << row.elapsed << ','
               << row.target << ','
               << row.plantOutput << ','
               << row.errorValue << ','
               << row.controlSignal << ','
               << (row.saturated ? 1 : 0) << '\n';
    }
}

void ControlLoopEngine::renderConsoleReport(std::ostream& stream, const LoopTrace& trace) {
    stream << '\n'
           << std::setw(6) << "Такт"
           << std::setw(10) << "Время"
           << std::setw(12) << "w(t)"
           << std::setw(13) << "y(t+1)"
           << std::setw(13) << "e(t+1)"
           << std::setw(13) << "u(t)"
           << std::setw(10) << "Огр."
           << '\n'
           << std::string(77, '-') << '\n'
           << std::fixed << std::setprecision(4);

    for (const auto& row : trace.samples) {
        stream << std::setw(6) << row.tickIndex
               << std::setw(10) << row.elapsed
               << std::setw(12) << row.target
               << std::setw(13) << row.plantOutput
               << std::setw(13) << row.errorValue
               << std::setw(13) << row.controlSignal
               << std::setw(10) << (row.saturated ? "ДА" : "нет")
               << '\n';
    }
}

} // namespace tmau::as06811
