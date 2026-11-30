/**
 * @file plant_models.cpp
 * @brief Реализация математических моделей объектов управления Варианта 20 (1.10, 2.4, 3.8).
 */

#include "plant_models.hpp"

#include <cmath>

namespace lab03 {

namespace {

void validateFiniteValue(double value, const char* label) {
    if (!std::isfinite(value)) {
        throw PlantDomainError(std::string("Некорректное нечисловое или бесконечное значение: ") + label);
    }
}

void validateTimeStep(double timeStep) {
    if (!std::isfinite(timeStep) || timeStep <= 0.0) {
        throw PlantDomainError("Шаг дискретизации delta_t должен быть строго положительным конечным числом.");
    }
}

} // namespace

LinearDelayPlant110::LinearDelayPlant110(double a1, double b1, double b2, double initialOutput)
    : a1_(a1), b1_(b1), b2_(b2), yCurr_(initialOutput), uPrev1_(0.0), uPrev2_(0.0) {
    validateFiniteValue(a1, "a1");
    validateFiniteValue(b1, "b1");
    validateFiniteValue(b2, "b2");
    validateFiniteValue(initialOutput, "initialOutput");
}

double LinearDelayPlant110::step(double controlSignal, double timeStep) {
    validateFiniteValue(controlSignal, "controlSignal");
    validateTimeStep(timeStep);

    const double nextY = a1_ * yCurr_ + b1_ * controlSignal + b2_ * uPrev2_;
    validateFiniteValue(nextY, "nextY");

    uPrev2_ = uPrev1_;
    uPrev1_ = controlSignal;
    yCurr_ = nextY;
    return yCurr_;
}

double LinearDelayPlant110::currentOutput() const noexcept {
    return yCurr_;
}

void LinearDelayPlant110::reset(double initialOutput) {
    validateFiniteValue(initialOutput, "initialOutput");
    yCurr_ = initialOutput;
    uPrev1_ = 0.0;
    uPrev2_ = 0.0;
}

std::string_view LinearDelayPlant110::description() const noexcept {
    return "Model 1.10: Linear Discrete Plant with Control Delay";
}

NonlinearCosLogPlant24::NonlinearCosLogPlant24(double a, double b, double initialOutput)
    : a_(a), b_(b), yCurr_(initialOutput) {
    validateFiniteValue(a, "a");
    validateFiniteValue(b, "b");
    validateFiniteValue(initialOutput, "initialOutput");
}

double NonlinearCosLogPlant24::step(double controlSignal, double timeStep) {
    validateFiniteValue(controlSignal, "controlSignal");
    validateTimeStep(timeStep);

    const double nextY = a_ * yCurr_ * std::cos(yCurr_) + b_ * std::log1p(std::abs(controlSignal));
    validateFiniteValue(nextY, "nextY");

    yCurr_ = nextY;
    return yCurr_;
}

double NonlinearCosLogPlant24::currentOutput() const noexcept {
    return yCurr_;
}

void NonlinearCosLogPlant24::reset(double initialOutput) {
    validateFiniteValue(initialOutput, "initialOutput");
    yCurr_ = initialOutput;
}

std::string_view NonlinearCosLogPlant24::description() const noexcept {
    return "Model 2.4: Nonlinear Cosine-Logarithmic Plant";
}

DifferentialQuadraticPlant38::DifferentialQuadraticPlant38(double a1, double a2, double b, double initialOutput)
    : a1_(a1), a2_(a2), b_(b), yCurr_(initialOutput) {
    validateFiniteValue(a1, "a1");
    validateFiniteValue(a2, "a2");
    validateFiniteValue(b, "b");
    validateFiniteValue(initialOutput, "initialOutput");
}

double DifferentialQuadraticPlant38::step(double controlSignal, double timeStep) {
    validateFiniteValue(controlSignal, "controlSignal");
    validateTimeStep(timeStep);

    const double derivative = -a1_ * yCurr_ - a2_ * yCurr_ * yCurr_ + b_ * controlSignal;
    const double nextY = yCurr_ + timeStep * derivative;
    validateFiniteValue(nextY, "nextY");

    yCurr_ = nextY;
    return yCurr_;
}

double DifferentialQuadraticPlant38::currentOutput() const noexcept {
    return yCurr_;
}

void DifferentialQuadraticPlant38::reset(double initialOutput) {
    validateFiniteValue(initialOutput, "initialOutput");
    yCurr_ = initialOutput;
}

std::string_view DifferentialQuadraticPlant38::description() const noexcept {
    return "Model 3.8: Differential Linear-Quadratic Decay Plant (Euler)";
}

} // namespace lab03
