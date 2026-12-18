/**
 * @file Model.cpp
 * @brief Реализация переходных уравнений объектов управления.
 */


#include "Model.h"
#include "StabilityAnalyzer.h"

#include <cmath>

bool Model::isStable() const {
    return true;
}

std::string Model::stabilityInfo() const {
    return "Для выбранной модели проверка устойчивости не предусмотрена.";
}

LinearModel18::LinearModel18(double a1Value, double a2Value,
    double b1Value, double b2Value)
    : a1(a1Value),
    a2(a2Value),
    b1(b1Value),
    b2(b2Value) {
}

double LinearModel18::nextStep(double yCurrent, double yPrevious,
    double uCurrent, double uPrevious, double) const {
    // Разностная модель использует оба предыдущих отсчёта; deltaT в уравнение не входит.
    const double output = a1 * yCurrent + a2 * yPrevious
        + b1 * uCurrent + b2 * uPrevious;

    return output;
}

std::string LinearModel18::name() const {
    return "Model 1.8 — линейная авторегрессионная модель";
}

bool LinearModel18::isStable() const {
    const auto result = StabilityAnalyzer::analyzeModel18(a1, a2);
    return result.isStable();
}

std::string LinearModel18::stabilityInfo() const {
    const auto result = StabilityAnalyzer::analyzeModel18(a1, a2);
    return result.message();
}

NonlinearModel210::NonlinearModel210(double aValue, double bValue)
    : a(aValue), b(bValue) {
}

double NonlinearModel210::nextStep(double yCurrent, double,
    double uCurrent, double, double) const {
    // tanh ограничивает вклад состояния, а куб входа сохраняет знак управления.
    const double statePart = a * std::tanh(yCurrent);
    const double inputPart = b * uCurrent * uCurrent * uCurrent;

    return statePart + inputPart;
}

std::string NonlinearModel210::name() const {
    return "Model 2.10 — нелинейная модель с tanh";
}

DifferentialModel32::DifferentialModel32(double bValue)
    : b(bValue) {
}

double DifferentialModel32::nextStep(double yCurrent, double,
    double uCurrent, double, double deltaT) const {
    // На каждом интервале управляющее воздействие считается постоянным.
    const double increment = deltaT * b * uCurrent;
    return yCurrent + increment;
}

std::string DifferentialModel32::name() const {
    return "Model 3.2 — дифференциальное уравнение с постоянным входом";
}

double getInputValue(InputSignal signal, int tau, double stepAmplitude) {
    // Ступень сохраняет амплитуду; импульс ненулевой только в начальной точке.
    if (signal == InputSignal::Step) {
        return stepAmplitude;
    }

    if (signal == InputSignal::Impulse) {
        return tau == 0 ? 1.0 : 0.0;
    }

    if (signal == InputSignal::Harmonic) {
        return std::sin(static_cast<double>(tau));
    }

    return 0.0;
}

std::string getInputSignalName(InputSignal signal) {
    switch (signal) {
    case InputSignal::Step:
        return "Ступенчатое воздействие";
    case InputSignal::Impulse:
        return "Импульсное воздействие";
    case InputSignal::Harmonic:
        return "Гармоническое воздействие";
    default:
        return "Неизвестное воздействие";
    }
}
