#include "DiffEquations.h"

#include <cmath>
#include <stdexcept>

SineDriveModel::SineDriveModel(double b, double dt) : b_(b), dt_(dt) {
    if (!std::isfinite(b) || !std::isfinite(dt)) {
        throw std::invalid_argument("Параметры модели 3.5 должны быть конечными числами");
    }
    if (dt <= 0.0) throw std::invalid_argument("Шаг интегрирования dt должен быть больше нуля");
}

double SineDriveModel::nextStep(double y, double u) const {
    return y + dt_ * b_ * std::sin(u);
}

std::string SineDriveModel::id() const {
    return "3.5";
}

std::string SineDriveModel::title() const {
    return "Гармоническое воздействие (метод Эйлера)";
}
