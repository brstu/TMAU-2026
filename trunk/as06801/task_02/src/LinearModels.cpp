#include "LinearModels.h"

#include <cmath>
#include <stdexcept>

#include "StabilityAnalyzer.h"

FirstOrderModel::FirstOrderModel(double a, double b) : a_(a), b_(b) {
    if (!std::isfinite(a) || !std::isfinite(b)) {
        throw std::invalid_argument("Коэффициенты a и b модели 1.1 должны быть конечными числами");
    }
}

double FirstOrderModel::nextStep(double y, double u) const {
    return a_ * y + b_ * u;
}

std::string FirstOrderModel::id() const {
    return "1.1";
}

std::string FirstOrderModel::title() const {
    return "Инерционное звено 1-го порядка";
}

bool FirstOrderModel::isStable() const {
    return StabilityAnalyzer::analyze({a_}).isStable();
}

std::string FirstOrderModel::stabilityInfo() const {
    return StabilityAnalyzer::analyze({a_}).message();
}
