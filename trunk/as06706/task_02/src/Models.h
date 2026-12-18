#pragma once

#include "Model.h"

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

/// Модель 1.2 — линейная дискретная модель с чистым запаздыванием управления.
class Model12Linear final : public Model {
private:
    double a_;
    double b_;
    int delay_;

public:
    Model12Linear(double a, double b, int delay) : a_(a), b_(b), delay_(delay) {
        if (delay_ < 1) {
            throw std::invalid_argument("Задержка k должна быть целым числом не меньше 1.");
        }
    }

    std::string name() const override { return "Model 1.2 — система с запаздыванием управления"; }
    std::string formula() const override { return "y(t+1) = a*y(t) + b*u(t-k)"; }

    double nextStep(int tau,
                    const std::vector<double>& y,
                    const std::vector<double>& u,
                    double) const override {
        const int delayedIndex = tau - delay_;
        const double delayedU = (delayedIndex >= 0)
                                    ? u[static_cast<std::size_t>(delayedIndex)]
                                    : 0.0;
        return a_ * y[static_cast<std::size_t>(tau)] + b_ * delayedU;
    }

    double coefficientA() const { return a_; }
    double coefficientB() const { return b_; }
    int delay() const { return delay_; }
};

/// Модель 2.4 — нелинейная модель логарифмического взаимодействия.
class Model24Nonlinear final : public Model {
private:
    double a_;
    double b_;

public:
    Model24Nonlinear(double a, double b) : a_(a), b_(b) {}

    std::string name() const override { return "Model 2.4 — логарифмическое взаимодействие"; }
    std::string formula() const override { return "y(t+1) = a*y(t)*cos(y(t)) + b*ln(1 + |u(t)|)"; }

    double nextStep(int tau,
                    const std::vector<double>& y,
                    const std::vector<double>& u,
                    double) const override {
        const auto index = static_cast<std::size_t>(tau);
        return a_ * y[index] * std::cos(y[index])
             + b_ * std::log1p(std::abs(u[index]));
    }

    double coefficientA() const { return a_; }
    double coefficientB() const { return b_; }
};

/// Модель 3.6 — дифференциальное уравнение кубического роста, шаг по Эйлеру.
class Model36Differential final : public Model {
private:
    double a_;
    double b_;

public:
    Model36Differential(double a, double b) : a_(a), b_(b) {}

    std::string name() const override { return "Model 3.6 — кубический рост и управление"; }
    std::string formula() const override { return "dy/dt = a*y^3 + b*u; Euler: y(t+1) = y(t) + dt*(a*y(t)^3 + b*u(t))"; }

    double nextStep(int tau,
                    const std::vector<double>& y,
                    const std::vector<double>& u,
                    double dt) const override {
        const auto index = static_cast<std::size_t>(tau);
        const double currentY = y[index];
        return currentY + dt * (a_ * currentY * currentY * currentY + b_ * u[index]);
    }

    double coefficientA() const { return a_; }
    double coefficientB() const { return b_; }
};
