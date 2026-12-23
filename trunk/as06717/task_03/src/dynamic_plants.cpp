#include "dynamic_plants.hpp"
#include <cmath>

namespace var8_sau {

Plant8Model1_8::Plant8Model1_8(double a1, double a2, double b1, double b2)
    : a1_(a1), a2_(a2), b1_(b1), b2_(b2),
      yPrev1_(0.0), yPrev2_(0.0), uPrev1_(0.0), uPrev2_(0.0) {}

void Plant8Model1_8::resetState(double y0) {
    yPrev1_ = y0;
    yPrev2_ = y0;
    uPrev1_ = 0.0;
    uPrev2_ = 0.0;
}

double Plant8Model1_8::output() const {
    return yPrev1_;
}

void Plant8Model1_8::stepForward(double u, double /*dt*/) {
    double yNext = a1_ * yPrev1_ + a2_ * yPrev2_ + b1_ * u + b2_ * uPrev1_;
    if (!std::isfinite(yNext)) {
        throw ModelDomainException("Model 1.8 produced non-finite value.");
    }
    yPrev2_ = yPrev1_;
    yPrev1_ = yNext;
    uPrev2_ = uPrev1_;
    uPrev1_ = u;
}

std::string Plant8Model1_8::name() const {
    return "Plant8Model1_8";
}

Plant8Model2_10::Plant8Model2_10(double alpha, double beta)
    : alpha_(alpha), beta_(beta), y_(0.0) {}

void Plant8Model2_10::resetState(double y0) {
    y_ = y0;
}

double Plant8Model2_10::output() const {
    return y_;
}

void Plant8Model2_10::stepForward(double u, double /*dt*/) {
    double yNext = alpha_ * std::tanh(y_) + beta_ * u * u * u;
    if (!std::isfinite(yNext)) {
        throw ModelDomainException("Model 2.10 produced non-finite value.");
    }
    y_ = yNext;
}

std::string Plant8Model2_10::name() const {
    return "Plant8Model2_10";
}

Plant8Model3_2::Plant8Model3_2(double beta)
    : beta_(beta), y_(0.0) {}

void Plant8Model3_2::resetState(double y0) {
    y_ = y0;
}

double Plant8Model3_2::output() const {
    return y_;
}

void Plant8Model3_2::stepForward(double u, double dt) {
    double yNext = y_ + dt * beta_ * u;
    if (!std::isfinite(yNext)) {
        throw ModelDomainException("Model 3.2 produced non-finite value.");
    }
    y_ = yNext;
}

std::string Plant8Model3_2::name() const {
    return "Plant8Model3_2";
}

} // namespace var8_sau
