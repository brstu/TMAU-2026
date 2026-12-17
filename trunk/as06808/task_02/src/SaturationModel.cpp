#include "SaturationModel.h"

SaturationModel::SaturationModel(double a, double b, double uMin, double uMax)
    : a_(a), b_(b), uMin_(uMin), uMax_(uMax) {}

double SaturationModel::saturate(double u, double uMin, double uMax) {
    if (u > uMax) {
        return uMax;
    }
    if (u < uMin) {
        return uMin;
    }
    return u;
}

double SaturationModel::nextY(double yCurr, double /*yPrev*/, double u, double /*uPrev*/) const {
    return a_ * yCurr + b_ * saturate(u, uMin_, uMax_);
}

std::string SaturationModel::title() const {
    return "Нелинейная модель с насыщением (sat)";
}
