#include "dynamic_plants.hpp"
#include <cmath>
#include <string>

namespace var8_sau {

static void ensureFinite(double val, const char* field) {
    if (!std::isfinite(val)) {
        throw ModelDomainException(std::string("Value must be finite: ") + field);
    }
}

Plant8Model1_8::Plant8Model1_8(double a1, double a2, double b1, double b2, double y0)
    : a1_(a1), a2_(a2), b1_(b1), b2_(b2), y0_(y0) {
    ensureFinite(a1, "a1"); ensureFinite(a2, "a2"); 
    ensureFinite(b1, "b1"); ensureFinite(b2, "b2");
}

double Plant8Model1_8::stepForward(double u, double) {
    ensureFinite(u, "u");
    // y(k+1) = a1*y(k) + a2*y(k-1) + b1*u(k) + b2*u(k-1)
    double nextY = a1_ * y0_ + a2_ * y1_ + b1_ * u + b2_ * u1_;
    y1_ = y0_; u1_ = u; y0_ = nextY;
    return y0_;
}
double Plant8Model1_8::output() const noexcept { return y0_; }
void Plant8Model1_8::resetState(double y0) { y0_ = y0; y1_ = 0; u1_ = 0; }
std::string_view Plant8Model1_8::title() const noexcept { return "Model 1.8: AR Linear Model"; }

Plant8Model2_10::Plant8Model2_10(double alpha, double beta, double y0)
    : alpha_(alpha), beta_(beta), y0_(y0) {
    ensureFinite(alpha, "alpha"); ensureFinite(beta, "beta");
}

double Plant8Model2_10::stepForward(double u, double) {
    ensureFinite(u, "u");
    // y(k+1) = alpha * tanh(y(k)) + beta * u^3
    double cubed = u * u * u;
    y0_ = alpha_ * std::tanh(y0_) + beta_ * cubed;
    return y0_;
}
double Plant8Model2_10::output() const noexcept { return y0_; }
void Plant8Model2_10::resetState(double y0) { y0_ = y0; }
std::string_view Plant8Model2_10::title() const noexcept { return "Model 2.10: Tanh Smoothing Model"; }

Plant8Model3_2::Plant8Model3_2(double beta, double y0) : beta_(beta), y0_(y0) {
    ensureFinite(beta, "beta"); ensureFinite(y0, "y0");
}

double Plant8Model3_2::stepForward(double u, double dt) {
    ensureFinite(u, "u"); ensureFinite(dt, "dt");
    // y(k+1) = y(k) + dt * beta * u
    y0_ = y0_ + dt * (beta_ * u);
    return y0_;
}
double Plant8Model3_2::output() const noexcept { return y0_; }
void Plant8Model3_2::resetState(double y0) { y0_ = y0; }
std::string_view Plant8Model3_2::title() const noexcept { return "Model 3.2: Integrator Model"; }

} // namespace var8_sau