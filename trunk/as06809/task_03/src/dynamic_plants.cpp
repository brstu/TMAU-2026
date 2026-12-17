/**
 * @file dynamic_plants.cpp
 * @brief Реализация математических моделей объектов управления Варианта 16 (1.6, 2.10, 3.4).
 */

#include "dynamic_plants.hpp"

#include <cmath>
#include <string>

namespace var16_sau {

namespace {

void ensureFinite(double val, const char* field) {
    if (!std::isfinite(val)) {
        throw ModelDomainException(std::string("Значение должно быть конечным числом: ") + field);
    }
}

void ensureValidDt(double dt) {
    if (!std::isfinite(dt) || dt <= 0.0) {
        throw ModelDomainException("Шаг времени delta_t должен быть строго положительным конечным числом.");
    }
}

} // namespace

ThirdOrderDelayPlant16::ThirdOrderDelayPlant16(double a1, double a2, double a3, double b, double startOutput)
    : a1_(a1), a2_(a2), a3_(a3), b_(b), y0_(startOutput) {
    ensureFinite(a1, "a1");
    ensureFinite(a2, "a2");
    ensureFinite(a3, "a3");
    ensureFinite(b, "b");
    ensureFinite(startOutput, "startOutput");
}

double ThirdOrderDelayPlant16::stepForward(double inputSignal, double timeStep) {
    ensureFinite(inputSignal, "inputSignal");
    ensureValidDt(timeStep);

    const double nextY = a1_ * y0_ + a2_ * y1_ + a3_ * y2_ + b_ * inputSignal;
    ensureFinite(nextY, "nextY");

    y2_ = y1_;
    y1_ = y0_;
    y0_ = nextY;
    return y0_;
}

double ThirdOrderDelayPlant16::output() const noexcept {
    return y0_;
}

void ThirdOrderDelayPlant16::resetState(double startOutput) {
    ensureFinite(startOutput, "startOutput");
    y0_ = startOutput;
    y1_ = 0.0;
    y2_ = 0.0;
}

std::string_view ThirdOrderDelayPlant16::title() const noexcept {
    return "Model 1.6: Third-Order Linear Dynamic Plant";
}

TanhCubicPlant210::TanhCubicPlant210(double a, double b, double startOutput)
    : a_(a), b_(b), y0_(startOutput) {
    ensureFinite(a, "a");
    ensureFinite(b, "b");
    ensureFinite(startOutput, "startOutput");
}

double TanhCubicPlant210::stepForward(double inputSignal, double timeStep) {
    ensureFinite(inputSignal, "inputSignal");
    ensureValidDt(timeStep);

    const double uCubed = inputSignal * inputSignal * inputSignal;
    const double nextY = a_ * std::tanh(y0_) + b_ * uCubed;
    ensureFinite(nextY, "nextY");

    y0_ = nextY;
    return y0_;
}

double TanhCubicPlant210::output() const noexcept {
    return y0_;
}

void TanhCubicPlant210::resetState(double startOutput) {
    ensureFinite(startOutput, "startOutput");
    y0_ = startOutput;
}

std::string_view TanhCubicPlant210::title() const noexcept {
    return "Model 2.10: Hyperbolic Tangent and Cubic Control Plant";
}

QuadraticDecayEulerPlant34::QuadraticDecayEulerPlant34(double a, double startOutput)
    : a_(a), y0_(startOutput) {
    ensureFinite(a, "a");
    ensureFinite(startOutput, "startOutput");
}

double QuadraticDecayEulerPlant34::stepForward(double inputSignal, double timeStep) {
    ensureFinite(inputSignal, "inputSignal");
    ensureValidDt(timeStep);

    const double rate = -a_ * y0_ * y0_ + inputSignal;
    const double nextY = y0_ + timeStep * rate;
    ensureFinite(nextY, "nextY");

    y0_ = nextY;
    return y0_;
}

double QuadraticDecayEulerPlant34::output() const noexcept {
    return y0_;
}

void QuadraticDecayEulerPlant34::resetState(double startOutput) {
    ensureFinite(startOutput, "startOutput");
    y0_ = startOutput;
}

std::string_view QuadraticDecayEulerPlant34::title() const noexcept {
    return "Model 3.4: Quadratic Self-Decay Differential Plant (Euler)";
}

} // namespace var16_sau
