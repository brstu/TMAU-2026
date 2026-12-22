#include "NonLinearModels.h"

#include <cmath>
#include <stdexcept>

DeadZoneModel::DeadZoneModel(double a, double b, double delta) : a_(a), b_(b), delta_(delta) {
    if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(delta)) {
        throw std::invalid_argument("Параметры модели 2.3 должны быть конечными числами");
    }
    if (delta < 0.0) throw std::invalid_argument("Ширина зоны нечувствительности delta не может быть отрицательной");
}

double DeadZoneModel::deadZone(double u, double delta) {
    if (u > delta) return u - delta;
    if (u < -delta) return u + delta;
    return 0.0;
}

double DeadZoneModel::nextStep(double y, double u) const {
    return a_ * y + b_ * deadZone(u, delta_);
}

std::string DeadZoneModel::id() const {
    return "2.3";
}

std::string DeadZoneModel::title() const {
    return "Зона нечувствительности";
}
