/**
 * @file thermal_objects.cpp
 * @brief Реализация математических моделей объектов управления Варианта 17 (1.7, 2.1, 3.5).
 */

#include "thermal_objects.hpp"

#include <cmath>
#include <string>

namespace var17_pid {

namespace {

void checkFinite(double value, const char* paramName) {
    if (!std::isfinite(value)) {
        throw ObjectStateError(std::string("Параметр должен быть конечным вещественным числом: ") + paramName);
    }
}

void checkPositiveStep(double deltaT) {
    if (!std::isfinite(deltaT) || deltaT <= 0.0) {
        throw ObjectStateError("Шаг квантования delta_t должен быть строго больше нуля.");
    }
}

} // namespace

MultiDelayLinearPlant17::MultiDelayLinearPlant17(double a, double b1, double b2, double b3, double initialState)
    : a_(a), b1_(b1), b2_(b2), b3_(b3), yCurr_(initialState) {
    checkFinite(a, "a");
    checkFinite(b1, "b1");
    checkFinite(b2, "b2");
    checkFinite(b3, "b3");
    checkFinite(initialState, "initialState");
}

double MultiDelayLinearPlant17::advance(double controlValue, double deltaT) {
    checkFinite(controlValue, "controlValue");
    checkPositiveStep(deltaT);

    const double nextState = a_ * yCurr_ + b1_ * controlValue + b2_ * uHist1_ + b3_ * uHist2_;
    checkFinite(nextState, "nextState");

    uHist2_ = uHist1_;
    uHist1_ = controlValue;
    yCurr_ = nextState;
    return yCurr_;
}

double MultiDelayLinearPlant17::state() const noexcept {
    return yCurr_;
}

void MultiDelayLinearPlant17::initialize(double initialState) {
    checkFinite(initialState, "initialState");
    yCurr_ = initialState;
    uHist1_ = 0.0;
    uHist2_ = 0.0;
}

std::string_view MultiDelayLinearPlant17::name() const noexcept {
    return "Model 1.7: Linear Plant with Multi-Step Control History";
}

QuadraticSinePlant21::QuadraticSinePlant21(double a, double b, double c, double d, double initialState)
    : a_(a), b_(b), c_(c), d_(d), yCurr_(initialState) {
    checkFinite(a, "a");
    checkFinite(b, "b");
    checkFinite(c, "c");
    checkFinite(d, "d");
    checkFinite(initialState, "initialState");
}

double QuadraticSinePlant21::advance(double controlValue, double deltaT) {
    checkFinite(controlValue, "controlValue");
    checkPositiveStep(deltaT);

    const double nextState = a_ * yCurr_ - b_ * yPrev_ * yPrev_
                             + c_ * controlValue + d_ * std::sin(uPrev_);
    checkFinite(nextState, "nextState");

    yPrev_ = yCurr_;
    uPrev_ = controlValue;
    yCurr_ = nextState;
    return yCurr_;
}

double QuadraticSinePlant21::state() const noexcept {
    return yCurr_;
}

void QuadraticSinePlant21::initialize(double initialState) {
    checkFinite(initialState, "initialState");
    yCurr_ = initialState;
    yPrev_ = 0.0;
    uPrev_ = 0.0;
}

std::string_view QuadraticSinePlant21::name() const noexcept {
    return "Model 2.1: Quadratic Feedback and Harmonic Input Plant";
}

HarmonicDriveEulerPlant35::HarmonicDriveEulerPlant35(double b, double initialState)
    : b_(b), yCurr_(initialState) {
    checkFinite(b, "b");
    checkFinite(initialState, "initialState");
}

double HarmonicDriveEulerPlant35::advance(double controlValue, double deltaT) {
    checkFinite(controlValue, "controlValue");
    checkPositiveStep(deltaT);

    const double slope = b_ * std::sin(controlValue);
    const double nextState = yCurr_ + deltaT * slope;
    checkFinite(nextState, "nextState");

    yCurr_ = nextState;
    return yCurr_;
}

double HarmonicDriveEulerPlant35::state() const noexcept {
    return yCurr_;
}

void HarmonicDriveEulerPlant35::initialize(double initialState) {
    checkFinite(initialState, "initialState");
    yCurr_ = initialState;
}

std::string_view HarmonicDriveEulerPlant35::name() const noexcept {
    return "Model 3.5: Harmonic Driving Force Differential Plant (Euler)";
}

} // namespace var17_pid
