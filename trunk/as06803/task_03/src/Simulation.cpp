/// @file Simulation.cpp
/// Расчёт ПИД и переходного процесса.
#include "Simulation.h"
#include <algorithm>
#include <stdexcept>

PID::PID(Gains gains, double dt, double limit)
    : gains_(gains), dt_(dt), limit_(limit) {
    if (!std::isfinite(dt) || dt <= 0 || !std::isfinite(limit) || limit <= 0 ||
        !std::isfinite(gains.kp) || !std::isfinite(gains.ki) || !std::isfinite(gains.kd))
        throw std::invalid_argument("Проверьте шаг, предел и коэффициенты");
}

double PID::update(double error) {
    const double derivative = first_ ? 0 : gains_.kd*(error-previous_)/dt_;
    first_ = false;
    previous_ = error;
    integral_ = std::clamp(integral_ + gains_.ki*dt_*error, -limit_, limit_);
    return std::clamp(gains_.kp*error + integral_ + derivative, -limit_, limit_);
}

Settings defaults(int number) {
    switch (number) {
    case 1: return {{0.7, 1.9, 0.015}, 100};
    case 2: return {{0.012, 0.06, 0.00015}, 8};
    case 3: return {{2, 0.15, 0.08}, 100};
    default: throw std::invalid_argument("Нет такой модели");
    }
}

const Model& plant(int number) {
    static const LinearModel18 linear;
    static const NonlinearModel210 nonlinear;
    static const DifferentialModel32 differential;
    switch (number) {
    case 1: return linear;
    case 2: return nonlinear;
    case 3: return differential;
    default: throw std::invalid_argument("Нет такой модели");
    }
}

std::vector<Sample> simulate(const Model& model, const Settings& s) {
    if (s.steps < 1 || s.steps > 1000000 || !std::isfinite(s.target) ||
        !std::isfinite(s.initial) || !std::isfinite(s.epsilon) || s.epsilon <= 0)
        throw std::invalid_argument("Проверьте температуру, число шагов и допуск");
    PID pid(s.gains, s.dt, s.limit);
    std::vector<Sample> rows;
    double y = s.initial;
    double previousY = y;
    double previousU = 0;
    for (int k = 0; k < s.steps; ++k) {
        const double error = s.target-y;
        if (s.mode == Mode::Tolerance && std::abs(error) <= s.epsilon) break;
        const double u = pid.update(error);
        const double next = model.nextStep(y, previousY, u, previousU, s.dt);
        if (!std::isfinite(next) || !std::isfinite(error))
            throw std::overflow_error("Переполнение при расчёте модели");
        rows.push_back({k*s.dt, y, error, u, next});
        previousY = y;
        previousU = u;
        y = next;
    }
    return rows;
}
