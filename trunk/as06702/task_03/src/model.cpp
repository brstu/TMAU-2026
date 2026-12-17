#include "model.h"
#include <stdexcept>

LinearModel12::LinearModel12(double a, double b, std::size_t delay)
    : a_(a), b_(b), delay_(delay) {
    if (delay_ == 0) throw std::invalid_argument("Задержка должна быть не меньше 1.");
}
std::string LinearModel12::name() const {
    return "Model 1.2 — линейная модель с задержкой";
}
double LinearModel12::nextStep(std::size_t tau, const std::vector<double>& y,
                               const std::vector<double>& u, double) const {
    const double delayed = tau >= delay_ ? u[tau - delay_] : 0.0;
    return a_ * y[tau] + b_ * delayed;
}

NonlinearModel26::NonlinearModel26(double a1, double a2, double b)
    : a1_(a1), a2_(a2), b_(b) {}
std::string NonlinearModel26::name() const {
    return "Model 2.6 — нелинейная полиномиальная модель";
}
double NonlinearModel26::nextStep(std::size_t tau, const std::vector<double>& y,
                                  const std::vector<double>& u, double) const {
    const double previous = tau > 0 ? y[tau - 1] : 0.0;
    return a1_ * y[tau] * y[tau] * y[tau] - a2_ * previous
           + b_ * u[tau] * u[tau];
}

DifferentialModel310::DifferentialModel310(double a, double b) : a_(a), b_(b) {}
std::string DifferentialModel310::name() const {
    return "Model 3.10 — дифференциальная модель";
}
double DifferentialModel310::nextStep(std::size_t tau, const std::vector<double>& y,
                                      const std::vector<double>& u, double dt) const {
    return y[tau] + dt * (-a_ * y[tau] + b_ + u[tau]);
}
