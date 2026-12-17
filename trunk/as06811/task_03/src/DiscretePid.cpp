/**
 * @file DiscretePid.cpp
 * @brief Реализация дискретного ПИД-регулятора.
 */

#include "DiscretePid.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace tmau::as06811 {

namespace {

bool checkConfigValidity(const RegulatorConfig& cfg) {
    const bool validGains = std::isfinite(cfg.kp) && cfg.kp >= 0.0
        && std::isfinite(cfg.ki) && cfg.ki >= 0.0
        && std::isfinite(cfg.kd) && cfg.kd >= 0.0;
    const bool validStep = std::isfinite(cfg.dt) && cfg.dt > 0.0;
    const bool validLimits = std::isfinite(cfg.uMin) && std::isfinite(cfg.uMax) && cfg.uMin <= cfg.uMax;
    return validGains && validStep && validLimits;
}

} // namespace

DiscretePid::DiscretePid(const RegulatorConfig& cfg)
    : cfg_(cfg) {
    if (!checkConfigValidity(cfg_)) {
        throw std::invalid_argument("Заданы недопустимые коэффициенты или пределы ПИД-регулятора.");
    }
}

DiscretePid DiscretePid::fromTimeParams(
    double k,
    double tInt,
    double tDiff,
    double dt,
    double uMin,
    double uMax,
    bool enableAntiWindup
) {
    if (!std::isfinite(k) || !std::isfinite(tDiff)) {
        throw std::invalid_argument("Параметры K и Td должны быть конечными.");
    }
    const double kiValue = (std::isfinite(tInt) && tInt > 0.0) ? (k / tInt) : 0.0;
    RegulatorConfig cfg;
    cfg.kp = k;
    cfg.ki = kiValue;
    cfg.kd = k * tDiff;
    cfg.dt = dt;
    cfg.uMin = uMin;
    cfg.uMax = uMax;
    cfg.enableAntiWindup = enableAntiWindup;
    return DiscretePid(cfg);
}

ControlTick DiscretePid::evaluate(double target, double feedback) {
    if (!std::isfinite(target) || !std::isfinite(feedback)) {
        throw std::invalid_argument("Уставка и обратная связь должны быть конечными числами.");
    }

    const double err = target - feedback;
    const double pDelta = cfg_.kp * (err - errHist_[0]);
    double iDelta = cfg_.ki * err * cfg_.dt;
    const double dDelta = (cfg_.kd / cfg_.dt) * (err - 2.0 * errHist_[0] + errHist_[1]);

    double rawControl = lastControl_ + pDelta + iDelta + dDelta;
    const bool upperWindup = rawControl > cfg_.uMax && err > 0.0;
    if (const bool lowerWindup = rawControl < cfg_.uMin && err < 0.0;
        cfg_.enableAntiWindup && (upperWindup || lowerWindup)) {
        iDelta = 0.0;
        rawControl = lastControl_ + pDelta + dDelta;
    }

    const bool clamped = rawControl > cfg_.uMax || rawControl < cfg_.uMin;
    const double boundedSignal = std::clamp(rawControl, cfg_.uMin, cfg_.uMax);

    errHist_[1] = errHist_[0];
    errHist_[0] = err;
    lastControl_ = boundedSignal;

    ControlTick tick;
    tick.err = err;
    tick.pDelta = pDelta;
    tick.iDelta = iDelta;
    tick.dDelta = dDelta;
    tick.signal = boundedSignal;
    tick.clamped = clamped;
    return tick;
}

void DiscretePid::clearState() {
    lastControl_ = 0.0;
    errHist_.fill(0.0);
}

double DiscretePid::coeffQ0() const {
    return cfg_.kp + cfg_.ki * cfg_.dt + (cfg_.kd / cfg_.dt);
}

double DiscretePid::coeffQ1() const {
    return -(cfg_.kp + 2.0 * (cfg_.kd / cfg_.dt));
}

double DiscretePid::coeffQ2() const {
    return cfg_.kd / cfg_.dt;
}

} // namespace tmau::as06811