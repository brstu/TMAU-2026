#include "Metrics.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace tmau::control {

QualityMetrics evaluateMetrics(const std::vector<Sample>& samples,
                               double sampleTime,
                               double setpoint,
                               double bandFraction) {
    QualityMetrics metrics;
    if (samples.empty()) {
        return metrics;
    }
    if (!std::isfinite(sampleTime) || sampleTime <= 0.0) {
        throw std::invalid_argument("evaluateMetrics: sampleTime must be positive");
    }
    if (!std::isfinite(setpoint)) {
        throw std::invalid_argument("evaluateMetrics: setpoint must be finite");
    }
    if (!std::isfinite(bandFraction) || bandFraction <= 0.0) {
        throw std::invalid_argument("evaluateMetrics: bandFraction must be positive");
    }

    double maximumOutput = samples.front().output;
    double maxAbsControl = 0.0;
    std::size_t saturatedSteps = 0;
    double iae = 0.0;
    double ise = 0.0;

    for (const Sample& sample : samples) {
        maximumOutput = std::max(maximumOutput, sample.output);
        maxAbsControl = std::max(maxAbsControl, std::abs(sample.control));
        if (sample.saturated) {
            ++saturatedSteps;
        }
        iae += std::abs(sample.error) * sampleTime;
        ise += sample.error * sample.error * sampleTime;
    }

    const double scale = std::abs(setpoint);
    const double band = std::max(scale * bandFraction, 1e-9);

    std::size_t lastOutside = samples.size();
    for (std::size_t i = 0; i < samples.size(); ++i) {
        if (std::abs(samples[i].error) > band) {
            lastOutside = i;
        }
    }

    metrics.settled = lastOutside < samples.size() - 1;
    if (lastOutside == samples.size()) {
        metrics.settlingTime = 0.0;
        metrics.settled = true;
    } else if (metrics.settled) {
        metrics.settlingTime = samples[lastOutside + 1].time;
    } else {
        metrics.settlingTime = samples.back().time;
    }

    if (scale > 0.0) {
        metrics.overshootPercent =
            std::max(0.0, (maximumOutput - setpoint) / setpoint * 100.0);
    }

    const std::size_t tailSize =
        std::max<std::size_t>(5, samples.size() / 10);
    const std::size_t effectiveTail = std::min(tailSize, samples.size());
    const std::size_t tailBegin = samples.size() - effectiveTail;
    double tailSum = 0.0;
    for (std::size_t i = tailBegin; i < samples.size(); ++i) {
        tailSum += samples[i].output;
    }
    metrics.steadyStateError = tailSum / static_cast<double>(effectiveTail) - setpoint;

    metrics.iae = iae;
    metrics.ise = ise;
    metrics.maxAbsControl = maxAbsControl;
    metrics.saturatedSteps = saturatedSteps;
    metrics.finalOutput = samples.back().output;
    return metrics;
}

}  // namespace tmau::control
