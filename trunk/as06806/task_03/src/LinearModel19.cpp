/**
 * @file LinearModel19.cpp
 * @brief Векторизованная по окну памяти реализация Модели 1.9 (вариант 9).
 */

#include "LinearModel19.h"

#include <algorithm>
#include <numeric>
#include <sstream>

namespace {

double computeWeightedHistory(
    const std::array<double, 3>& coeffs,
    const std::array<double, 3>& history
) {
    return std::inner_product(coeffs.cbegin(), coeffs.cend(), history.cbegin(), 0.0);
}

void pushWindowSample(std::array<double, 3>& window, double newestOutput) {
    std::rotate(window.rbegin(), window.rbegin() + 1, window.rend());
    window.front() = newestOutput;
}

} // namespace

LinearModel19::LinearModel19(
    double a1,
    double a2,
    double a3,
    double b1,
    double y0,
    double yMinus1,
    double yMinus2
)
    : arCoeffs_{a1, a2, a3},
      inputGain_(b1),
      seedState_{y0, yMinus1, yMinus2},
      stateWindow_(seedState_) {
}

void LinearModel19::reset() {
    stateWindow_ = seedState_;
}

double LinearModel19::step(double controlSignal) {
    const double predicted =
        computeWeightedHistory(arCoeffs_, stateWindow_) + inputGain_ * controlSignal;
    pushWindowSample(stateWindow_, predicted);
    return predicted;
}

std::string LinearModel19::name() const {
    return "Модель 1.9 (линейная)";
}

std::string LinearModel19::csvName() const {
    return "Model_1_9";
}

std::string LinearModel19::equation() const {
    std::ostringstream formula;
    formula << "y[k+1] = (" << arCoeffs_[0] << ")*y[k] + (" << arCoeffs_[1]
            << ")*y[k-1] + (" << arCoeffs_[2] << ")*y[k-2] + (" << inputGain_
            << ")*u[k]";
    return formula.str();
}
