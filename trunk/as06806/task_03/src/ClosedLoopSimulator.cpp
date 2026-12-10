/**
 * @file ClosedLoopSimulator.cpp
 * @brief Реализация замкнутого симулятора САУ (Режим А и Режим Б).
 */

#include "ClosedLoopSimulator.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <string>

namespace {

void validateConfig(const SimulationConfig& config) {
    if (!std::isfinite(config.setpoint) || !std::isfinite(config.initialOutput)) {
        throw std::invalid_argument("Уставка и начальный выход должны быть конечными числами.");
    }
    if (config.mode == SimulationMode::FixedSteps) {
        if (config.steps <= 0) {
            throw std::invalid_argument("Количество шагов в Режиме А должно быть больше нуля.");
        }
    } else {
        if (!std::isfinite(config.tolerance) || config.tolerance <= 0.0) {
            throw std::invalid_argument("Допуск epsilon в Режиме Б должен быть положительным.");
        }
        if (config.settleWindow <= 0 || config.maxSteps <= 0) {
            throw std::invalid_argument("Окно стабилизации и лимит шагов должны быть > 0.");
        }
    }
}

std::string sanitizeCsvToken(std::string_view text) {
    std::string clean;
    clean.reserve(text.size());
    for (const unsigned char ch : text) {
        if (ch >= 0x20U && ch != 0x7FU && ch != '"' && ch != ',') {
            clean.push_back(static_cast<char>(ch));
        }
    }
    return clean.empty() ? "Model" : clean;
}

ControlQualityMetrics computeMetrics(
    const std::vector<ClosedLoopPoint>& points,
    double finalSetpoint,
    bool converged
) {
    ControlQualityMetrics metrics;
    metrics.converged = converged;
    if (points.empty()) {
        return metrics;
    }

    double maxOutput = points.front().output;
    for (const auto& pt : points) {
        if (pt.output > maxOutput) {
            maxOutput = pt.output;
        }
        metrics.iae += std::abs(pt.error);
        const double absControl = std::abs(pt.control);
        if (absControl > metrics.maxAbsControl) {
            metrics.maxAbsControl = absControl;
        }
        if (pt.saturated) {
            ++metrics.saturatedSteps;
        }
    }

    metrics.steadyStateError = points.back().error;
    if (std::abs(finalSetpoint) > 1.0e-9 && maxOutput > finalSetpoint) {
        metrics.overshootPercent =
            ((maxOutput - finalSetpoint) / std::abs(finalSetpoint)) * 100.0;
    }
    return metrics;
}

} // namespace

SimulationResult ClosedLoopSimulator::run(
    Model& model,
    PidController& controller,
    const SimulationConfig& config
) {
    return runWithProfile(
        model,
        controller,
        config,
        [sp = config.setpoint](int) { return sp; }
    );
}

SimulationResult ClosedLoopSimulator::runWithProfile(
    Model& model,
    PidController& controller,
    const SimulationConfig& config,
    const std::function<double(int)>& setpointFn
) {
    validateConfig(config);

    model.reset();
    controller.reset();

    const int limit = (config.mode == SimulationMode::FixedSteps)
        ? config.steps
        : config.maxSteps;
    const double dt = controller.gains().dt;

    SimulationResult result;
    result.points.reserve(static_cast<std::size_t>(std::min(limit, 4096)));

    double currentY = config.initialOutput;
    double lastSetpoint = config.setpoint;
    int settleStreak = 0;
    bool converged = (config.mode == SimulationMode::FixedSteps);

    for (int k = 0; k < limit; ++k) {
        const double w = setpointFn(k);
        lastSetpoint = w;
        const PidStepOutput pid = controller.compute(w, currentY);
        const double nextY = model.step(pid.control);

        if (!std::isfinite(nextY) || std::abs(nextY) > kDivergenceLimit) {
            throw SimulationError("Неустойчивость замкнутой САУ: выход объекта вышел за допустимые пределы.");
        }

        const double postError = w - nextY;
        ClosedLoopPoint point;
        point.step = k + 1;
        point.time = static_cast<double>(k) * dt;
        point.setpoint = w;
        point.output = nextY;
        point.error = postError;
        point.control = pid.control;
        point.saturated = pid.saturated;
        result.points.push_back(point);

        currentY = nextY;

        if (config.mode == SimulationMode::Tolerance) {
            if (std::abs(postError) <= config.tolerance) {
                ++settleStreak;
                if (settleStreak >= config.settleWindow) {
                    converged = true;
                    break;
                }
            } else {
                settleStreak = 0;
            }
        }
    }

    result.metrics = computeMetrics(result.points, lastSetpoint, converged);
    return result;
}

void ClosedLoopSimulator::writeCsv(
    std::ostream& out,
    const SimulationResult& result,
    std::string_view modelCsvName
) {
    const std::string safeModel = sanitizeCsvToken(modelCsvName);
    out << "# model=" << safeModel << '\n';
    out << "step,time,setpoint,output,error,control,saturated\n";
    out << std::fixed << std::setprecision(6);
    for (const auto& pt : result.points) {
        out << pt.step << ','
            << pt.time << ','
            << pt.setpoint << ','
            << pt.output << ','
            << pt.error << ','
            << pt.control << ','
            << (pt.saturated ? 1 : 0) << '\n';
    }
}

void ClosedLoopSimulator::printTable(std::ostream& out, const SimulationResult& result) {
    out << '\n'
        << std::setw(6) << "Шаг"
        << std::setw(10) << "t"
        << std::setw(12) << "w(t)"
        << std::setw(13) << "y(t+1)"
        << std::setw(13) << "e(t+1)"
        << std::setw(13) << "u(t)"
        << std::setw(10) << "Насыщ."
        << '\n'
        << std::string(77, '-') << '\n'
        << std::fixed << std::setprecision(4);

    for (const auto& pt : result.points) {
        out << std::setw(6) << pt.step
            << std::setw(10) << pt.time
            << std::setw(12) << pt.setpoint
            << std::setw(13) << pt.output
            << std::setw(13) << pt.error
            << std::setw(13) << pt.control
            << std::setw(10) << (pt.saturated ? "ДА" : "нет")
            << '\n';
    }
}
