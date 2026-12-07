/**
 * @file ClosedLoop.cpp
 * @brief Реализация замкнутого контура и расчёта показателей качества.
 */
#include "ClosedLoop.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {

    /// Один такт: регулятор считает u по текущему выходу, объект делает шаг
    LoopSample loopStep(Model& plant, PIDController& pid, double setpoint, int k) {
        LoopSample s;
        s.k = k;
        s.t = k * pid.dt();
        s.w = setpoint;
        s.y = plant.getY();
        s.e = setpoint - s.y;
        s.u = pid.update(s.e);
        plant.calculateNext(s.u);
        return s;
    }

    void validate(const SimConfig& config) {
        if (config.mode == SimMode::FixedSteps) {
            if (config.steps < 1) {
                throw std::invalid_argument("Mode A: number of steps must be >= 1");
            }
            return;
        }
        if (!(config.epsilon > 0.0)) {
            throw std::invalid_argument("Mode B: epsilon must be positive");
        }
        if (config.holdSteps < 1 || config.maxSteps < 1) {
            throw std::invalid_argument("Mode B: holdSteps and maxSteps must be >= 1");
        }
    }

} // namespace

SimResult simulateClosedLoop(Model& plant, PIDController& pid, double setpoint,
                             const SimConfig& config) {
    validate(config);
    plant.reset();
    pid.reset();

    SimResult result;
    if (config.mode == SimMode::FixedSteps) {
        result.samples.reserve(static_cast<size_t>(config.steps));
        for (int k = 0; k < config.steps; ++k) {
            result.samples.push_back(loopStep(plant, pid, setpoint, k));
        }
        return result;
    }

    int inside = 0; // сколько тактов подряд |e| <= epsilon
    for (int k = 0; k < config.maxSteps; ++k) {
        result.samples.push_back(loopStep(plant, pid, setpoint, k));
        const double e = result.samples.back().e;
        const bool diverged = !std::isfinite(e); // процесс разошёлся
        inside = (!diverged && std::fabs(e) <= config.epsilon) ? inside + 1 : 0;
        if (inside >= config.holdSteps) {
            result.settled = true;
            result.settledAt = k;
        }
        if (diverged || result.settled) {
            break;
        }
    }
    return result;
}

std::vector<LoopSample> simulateOpenLoop(Model& plant, double input, int steps, double dt) {
    plant.reset();
    std::vector<LoopSample> samples;
    samples.reserve(static_cast<size_t>(std::max(steps, 0)));
    for (int k = 0; k < steps; ++k) {
        LoopSample s;
        s.k = k;
        s.t = k * dt;
        s.y = plant.getY();
        s.u = input;
        plant.calculateNext(input);
        samples.push_back(s);
    }
    return samples;
}

QualityMetrics computeMetrics(const std::vector<LoopSample>& samples, double band) {
    QualityMetrics m;
    if (samples.empty()) {
        return m;
    }
    const double w = samples.front().w;
    const double y0 = samples.front().y;
    const double span = w - y0;
    const double dt = (samples.size() > 1) ? samples[1].t - samples[0].t : 0.0;

    double yMax = y0;
    double t10 = -1.0;
    double t90 = -1.0;
    for (const auto& s : samples) {
        yMax = std::max(yMax, s.y);
        m.iae += std::fabs(s.e) * dt;
        m.maxControl = std::max(m.maxControl, std::fabs(s.u));
        const double part = (std::fabs(span) > 0.0) ? (s.y - y0) / span : 0.0;
        if (t10 < 0.0 && part >= 0.1) {
            t10 = s.t;
        }
        if (t90 < 0.0 && part >= 0.9) {
            t90 = s.t;
        }
    }
    if (t10 >= 0.0 && t90 >= 0.0) {
        m.riseTime = t90 - t10;
    }
    if (span > 0.0 && yMax > w) {
        m.overshoot = (yMax - w) / span * 100.0;
    }
    m.steadyError = std::fabs(samples.back().e);

    // Время установления: после него выход не покидает полосу ±band*|w|
    const double tolerance = band * std::fabs(w != 0.0 ? w : span);
    int lastOutside = -1;
    for (size_t i = 0; i < samples.size(); ++i) {
        if (std::fabs(samples[i].e) > tolerance) {
            lastOutside = static_cast<int>(i);
        }
    }
    if (lastOutside + 1 < static_cast<int>(samples.size())) {
        m.settlingTime = samples[static_cast<size_t>(lastOutside + 1)].t;
    }
    return m;
}
