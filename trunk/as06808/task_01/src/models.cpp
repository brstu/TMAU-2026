#include "models.hpp"

// ------------------------------------------------------------------- линейная

LinearModel::LinearModel(double a1, double a2, double b1, double b2)
    : a1_(a1), a2_(a2), b1_(b1), b2_(b2) {}

void LinearModel::reset(double y0) {
    y_ = y0;
    previousY_ = y0;
    previousU_ = 0.0;
}

double LinearModel::advance(double u) {
    const double next = a1_ * y_ + a2_ * previousY_ + b1_ * u + b2_ * previousU_;
    previousY_ = y_;
    previousU_ = u;
    y_ = next;
    return y_;
}

double LinearModel::value() const noexcept {
    return y_;
}

std::string LinearModel::label() const {
    return "Линейная модель 1.8";
}

// ----------------------------------------------------------------- насыщение

SaturatedModel::SaturatedModel(double a, double b, double lower, double upper)
    : a_(a), b_(b), lower_(lower), upper_(upper) {}

void SaturatedModel::reset(double y0) {
    y_ = y0;
}

double SaturatedModel::advance(double u) {
    y_ = a_ * y_ + b_ * clampToLimits(u, lower_, upper_);
    return y_;
}

double SaturatedModel::value() const noexcept {
    return y_;
}

std::string SaturatedModel::label() const {
    return "Нелинейная модель с насыщением";
}

double SaturatedModel::clampToLimits(double u, double lower, double upper) {
    if (u < lower) {
        return lower;
    }
    if (u > upper) {
        return upper;
    }
    return u;
}

// ---------------------------------------------------------------- кубическая

CubicModel::CubicModel(double a, double b, double dt) : a_(a), b_(b), dt_(dt) {}

void CubicModel::reset(double y0) {
    y_ = y0;
}

double CubicModel::advance(double u) {
    y_ = y_ + dt_ * (a_ * y_ * y_ * y_ + b_ * u);
    return y_;
}

double CubicModel::value() const noexcept {
    return y_;
}

std::string CubicModel::label() const {
    return "Дифференциальная модель 3.6";
}

// -------------------------------------------------------------------- фабрика

std::unique_ptr<Model> makeModel(int number) {
    switch (number) {
    case 2:
        return std::make_unique<SaturatedModel>(0.7, 1.0, -1.5, 1.5);
    case 3:
        return std::make_unique<CubicModel>(-0.05, 0.8, 0.1);
    default:
        return std::make_unique<LinearModel>(0.6, -0.25, 0.4, 0.15);
    }
}
