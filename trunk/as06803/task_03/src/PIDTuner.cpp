/**
 * @file PIDTuner.cpp
 * @brief Перебор коэффициентов и отбрасывание некорректных переходных процессов.
 */

#include "PIDTuner.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

namespace {
// Поиск ограничен конечными неотрицательными коэффициентами заданной сетки.
bool isValidGain(double gain) {
    return std::isfinite(gain) && gain >= 0.0;
}

// Нечисловые и бесконечные результаты нельзя использовать для сравнения качества.
bool isFiniteSample(const SimulationPoint& point) {
    return std::isfinite(point.error) &&
           std::isfinite(point.output) &&
           std::isfinite(point.control);
}

// Сравнение по MAE корректно при одинаковых уставке, начальном состоянии и горизонте.
void validateSearch(const SimulationConfig& config, const TuningOptions& options) {
    const bool validSimulation =
        config.mode == SimulationMode::FixedSteps &&
        config.steps > 0 &&
        std::isfinite(config.deltaT) && config.deltaT > 0.0 &&
        std::isfinite(config.setpoint) &&
        std::isfinite(config.initialValue);

    const bool validLimits =
        std::isfinite(options.minControl) &&
        std::isfinite(options.maxControl) &&
        options.minControl < options.maxControl &&
        std::isfinite(options.tolerance) && options.tolerance > 0.0;

    if (!validSimulation || !validLimits) {
        throw std::invalid_argument("Invalid PID tuning configuration.");
    }
}
}

TuningResult tunePID(const Model& model, const SimulationConfig& config,
                     const std::vector<PIDGains>& candidates,
                     const TuningOptions& options) {
    validateSearch(config, options);
    // До расчёта первого допустимого кандидата результата поиска ещё не существует.
    std::optional<TuningResult> best;
    std::size_t evaluated = 0;
    std::size_t rejected = 0;

    for (const auto& gains : candidates) {
        if (!isValidGain(gains.kp) || !isValidGain(gains.ki) ||
            !isValidGain(gains.kd)) {
            ++rejected;
            continue;
        }

        // Every candidate starts with a fresh controller and the same plant state.
        PIDController controller(gains.kp, gains.ki, gains.kd,
                                 options.minControl, options.maxControl);
        const auto points = runPIDSimulation(model, controller, config);
        if (!std::all_of(points.begin(), points.end(), isFiniteSample)) {
            ++rejected;
            continue;
        }

        const auto metrics = evaluateResponse(points, config.deltaT, options.tolerance);
        // Конечные отсчёты сами по себе не исключают переполнения при накоплении квадратов ошибок.
        if (!std::isfinite(metrics.meanAbsoluteError) ||
            !std::isfinite(metrics.rootMeanSquareError) ||
            !std::isfinite(metrics.integralAbsoluteError)) {
            ++rejected;
            continue;
        }

        ++evaluated;
        // On an equal score retain the first candidate for deterministic results.
        if (!best.has_value() ||
            metrics.meanAbsoluteError < best->metrics.meanAbsoluteError) {
            best = TuningResult{gains, metrics, 0, 0};
        }
    }

    // Не следует возвращать коэффициенты по умолчанию, если ни одна комбинация не прошла проверку.
    if (!best.has_value()) {
        throw std::invalid_argument("No valid PID tuning candidate.");
    }

    best->evaluatedCandidates = evaluated;
    best->rejectedCandidates = rejected;
    return best.value();
}
