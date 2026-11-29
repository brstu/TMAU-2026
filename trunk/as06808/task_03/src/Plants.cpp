#include "Plants.h"

#include <sstream>

// ---------------------------------------------------------------- LinearPlant

LinearPlant::LinearPlant(double a1, double a2, double b1, double b2)
    : a1_(a1), a2_(a2), b1_(b1), b2_(b2), y_(0.0), yPrev_(0.0), uPrev_(0.0) {}

void LinearPlant::reset(double y0) {
    y_ = y0;
    yPrev_ = y0;
    uPrev_ = 0.0;
}

double LinearPlant::step(double u) {
    const double yNext = a1_ * y_ + a2_ * yPrev_ + b1_ * u + b2_ * uPrev_;
    yPrev_ = y_;
    y_ = yNext;
    uPrev_ = u;
    return y_;
}

double LinearPlant::output() const {
    return y_;
}

std::string LinearPlant::name() const {
    return "Линейный объект 1.8";
}

double LinearPlant::staticGain() const {
    const double denominator = 1.0 - a1_ - a2_;
    if (denominator == 0.0) {
        return 0.0;
    }
    return (b1_ + b2_) / denominator;
}

// ------------------------------------------------------------ SaturationPlant

SaturationPlant::SaturationPlant(double a, double b, double uMin, double uMax)
    : a_(a), b_(b), uMin_(uMin), uMax_(uMax), y_(0.0) {}

void SaturationPlant::reset(double y0) {
    y_ = y0;
}

double SaturationPlant::step(double u) {
    y_ = a_ * y_ + b_ * saturate(u, uMin_, uMax_);
    return y_;
}

double SaturationPlant::output() const {
    return y_;
}

std::string SaturationPlant::name() const {
    return "Нелинейный объект с насыщением";
}

double SaturationPlant::saturate(double u, double uMin, double uMax) {
    if (u < uMin) {
        return uMin;
    }
    if (u > uMax) {
        return uMax;
    }
    return u;
}

// ----------------------------------------------------------------- CubicPlant

CubicPlant::CubicPlant(double a, double b, double dt) : a_(a), b_(b), dt_(dt), y_(0.0) {}

void CubicPlant::reset(double y0) {
    y_ = y0;
}

double CubicPlant::step(double u) {
    y_ = y_ + dt_ * (a_ * y_ * y_ * y_ + b_ * u);
    return y_;
}

double CubicPlant::output() const {
    return y_;
}

std::string CubicPlant::name() const {
    return "Объект с уравнением y' = a*y^3 + b*u";
}
