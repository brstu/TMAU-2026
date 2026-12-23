/**
 * @file NonlinearModel21.cpp
 * @brief Расчётный модуль нелинейной Модели 2.1 для контура ПИД-регулирования.
 */

#include "NonlinearModel21.h"

#include <cmath>
#include <sstream>

namespace {

double computeLinearChannel(double yNow, double uNow, double linearWeight, double driveWeight) {
    return linearWeight * yNow + driveWeight * uNow;
}

double computeNonlinearTerm(double yLag, double uLag, double quadWeight, double sineWeight) {
    const double quadraticFeedback = quadWeight * (yLag * yLag);
    const double harmonicDisturbance = sineWeight * std::sin(uLag);
    return harmonicDisturbance - quadraticFeedback;
}

} // namespace

NonlinearModel21::NonlinearModel21(
    double a,
    double b,
    double c,
    double d,
    double y0,
    double yMinus1,
    double uMinus1
)
    : coeffs_{a, b, c, d},
      origin_{y0, yMinus1, uMinus1},
      runtime_(origin_) {
}

void NonlinearModel21::reset() {
    runtime_ = origin_;
}

double NonlinearModel21::step(double controlSignal) {
    const double baseResponse = computeLinearChannel(
        runtime_.currentY,
        controlSignal,
        coeffs_.linearY,
        coeffs_.directU
    );
    const double nonlinearShift = computeNonlinearTerm(
        runtime_.delayedY,
        runtime_.delayedU,
        coeffs_.quadraticY,
        coeffs_.sineLagU
    );
    const double nextY = baseResponse + nonlinearShift;

    runtime_ = PhaseMemory{nextY, runtime_.currentY, controlSignal};
    return nextY;
}

std::string NonlinearModel21::name() const {
    return "Модель 2.1 (нелинейная)";
}

std::string NonlinearModel21::csvName() const {
    return "Model_2_1";
}

std::string NonlinearModel21::equation() const {
    std::ostringstream desc;
    desc << "y[k+1] = " << coeffs_.linearY << "*y[k] - " << coeffs_.quadraticY
         << "*y[k-1]^2 + " << coeffs_.directU << "*u[k] + " << coeffs_.sineLagU
         << "*sin(u[k-1])";
    return desc.str();
}
