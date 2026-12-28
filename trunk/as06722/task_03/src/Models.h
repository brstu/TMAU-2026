#pragma once

#include "Model.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @brief Model 1.4 — дискретный интегратор с потерями.
 *
 * @f[ y_{\tau+1} = a y_{\tau} + b (u_{\tau} - u_{\tau-1}) @f]
 */
class Model14Linear final : public Model {
private:
    double a_;
    double b_;

public:
    Model14Linear(double a, double b) : a_(a), b_(b) {}

    std::string name() const override { return "Model 1.4 — дискретный интегратор с потерями"; }
    std::string formula() const override { return "y(t+1) = a*y(t) + b*(u(t) - u(t-1))"; }

    double nextStep(int tau,
                    const std::vector<double>& y,
                    const std::vector<double>& u,
                    double) const override {
        const double previousU = (tau > 0) ? u[static_cast<std::size_t>(tau - 1)] : 0.0;
        return a_ * y[static_cast<std::size_t>(tau)]
             + b_ * (u[static_cast<std::size_t>(tau)] - previousU);
    }

    double coefficientA() const { return a_; }
    double coefficientB() const { return b_; }
};

/**
 * @brief Model 2.8 — логистическая модель с возмущением.
 *
 * @f[ y_{\tau+1} = a y_{\tau}(1-y_{\tau}) + b u_{\tau}
 *     + c \sin(y_{\tau-1} u_{\tau}) @f]
 */
class Model28Nonlinear final : public Model {
private:
    double a_;
    double b_;
    double c_;

public:
    Model28Nonlinear(double a, double b, double c) : a_(a), b_(b), c_(c) {}

    std::string name() const override { return "Model 2.8 — логистическая модель с возмущением"; }
    std::string formula() const override { return "y(t+1) = a*y(t)*(1-y(t)) + b*u(t) + c*sin(y(t-1)*u(t))"; }

    double nextStep(int tau,
                    const std::vector<double>& y,
                    const std::vector<double>& u,
                    double) const override {
        const auto index = static_cast<std::size_t>(tau);
        const double previousY = (tau > 0) ? y[index - 1] : y[0];
        return a_ * y[index] * (1.0 - y[index])
             + b_ * u[index]
             + c_ * std::sin(previousY * u[index]);
    }

    double coefficientA() const { return a_; }
    double coefficientB() const { return b_; }
    double coefficientC() const { return c_; }
};

/**
 * @brief Model 3.2 — постоянное входное воздействие.
 *
 * @f[ \frac{dy}{dt} = b u, \qquad y_{\tau+1} = y_{\tau} + \Delta t\, b u_{\tau} @f]
 */
class Model32Differential final : public Model {
private:
    double b_;

public:
    explicit Model32Differential(double b) : b_(b) {}

    std::string name() const override { return "Model 3.2 — постоянное входное воздействие"; }
    std::string formula() const override { return "dy/dt = b*u; Euler: y(t+1) = y(t) + dt*b*u(t)"; }

    double nextStep(int tau,
                    const std::vector<double>& y,
                    const std::vector<double>& u,
                    double dt) const override {
        const auto index = static_cast<std::size_t>(tau);
        return y[index] + dt * b_ * u[index];
    }

    double coefficientB() const { return b_; }
};
