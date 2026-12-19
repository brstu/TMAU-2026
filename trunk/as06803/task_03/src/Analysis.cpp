#include "Analysis.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <optional>

ResponseMetrics evaluateResponse(const std::vector<SimulationPoint>& points,
                                 double deltaT, double tolerance) {
    if (points.empty() || !std::isfinite(deltaT) || deltaT <= 0.0 ||
        !std::isfinite(tolerance) || tolerance <= 0.0) {
        throw std::invalid_argument("Invalid response analysis parameters.");
    }

    ResponseMetrics metrics{};
    double squaredErrorSum = 0.0;
    double previousAbsoluteError = 0.0;
    bool firstPoint = true;

    for (const auto& point : points) {
        if (!std::isfinite(point.error)) {
            throw std::invalid_argument("Response contains a non-finite error.");
        }

        const double magnitude = std::abs(point.error);
        metrics.meanAbsoluteError += magnitude;
        squaredErrorSum += magnitude * magnitude;
        metrics.maximumAbsoluteError =
            std::max(metrics.maximumAbsoluteError, magnitude);

        if (!firstPoint) {
            metrics.integralAbsoluteError +=
                0.5 * (previousAbsoluteError + magnitude) * deltaT;
        }
        firstPoint = false;
        previousAbsoluteError = magnitude;

        if (magnitude > tolerance) {
            metrics.settlingStep.reset();
        } else if (!metrics.settlingStep.has_value()) {
            metrics.settlingStep = point.tau;
        }
    }

    const double sampleCount = static_cast<double>(points.size());
    metrics.meanAbsoluteError /= sampleCount;
    metrics.rootMeanSquareError = std::sqrt(squaredErrorSum / sampleCount);
    metrics.finalAbsoluteError = previousAbsoluteError;
    return metrics;
}

namespace {
bool isValidGain(double gain) {
    return std::isfinite(gain) && gain >= 0.0;
}

bool isFiniteSample(const SimulationPoint& point) {
    return std::isfinite(point.error) &&
           std::isfinite(point.output) &&
           std::isfinite(point.control);
}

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
    std::optional<TuningResult> best;
    std::size_t evaluated = 0;
    std::size_t rejected = 0;

    for (const auto& gains : candidates) {
        if (!isValidGain(gains.kp) || !isValidGain(gains.ki) ||
            !isValidGain(gains.kd)) {
            ++rejected;
            continue;
        }

        PIDController controller(gains.kp, gains.ki, gains.kd,
                                 options.minControl, options.maxControl);
        const auto points = runPIDSimulation(model, controller, config);
        if (!std::all_of(points.begin(), points.end(), isFiniteSample)) {
            ++rejected;
            continue;
        }

        const auto metrics = evaluateResponse(points, config.deltaT, options.tolerance);
        if (!std::isfinite(metrics.meanAbsoluteError) ||
            !std::isfinite(metrics.rootMeanSquareError) ||
            !std::isfinite(metrics.integralAbsoluteError)) {
            ++rejected;
            continue;
        }

        ++evaluated;
        if (!best.has_value() ||
            metrics.meanAbsoluteError < best->metrics.meanAbsoluteError) {
            best = TuningResult{gains, metrics, 0, 0};
        }
    }

    if (!best.has_value()) {
        throw std::invalid_argument("No valid PID tuning candidate.");
    }

    best->evaluatedCandidates = evaluated;
    best->rejectedCandidates = rejected;
    return best.value();
}
