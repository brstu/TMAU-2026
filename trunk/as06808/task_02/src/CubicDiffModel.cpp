#include "CubicDiffModel.h"

CubicDiffModel::CubicDiffModel(double a, double b, double dt)
    : a_(a), b_(b), dt_(dt) {}

double CubicDiffModel::nextY(double yCurr, double /*yPrev*/, double u, double /*uPrev*/) const {
    return yCurr + dt_ * (a_ * yCurr * yCurr * yCurr + b_ * u);
}

std::string CubicDiffModel::title() const {
    return "Дифференциальная модель 3.6 (y' = a*y^3 + b*u)";
}
