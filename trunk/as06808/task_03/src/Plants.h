#pragma once

#include <string>

#include "IPlant.h"

/**
 * @brief Линейный объект (модель 1.8) с внутренним состоянием.
 *
 * y(tau + 1) = a1 * y(tau) + a2 * y(tau - 1) + b1 * u(tau) + b2 * u(tau - 1)
 */
class LinearPlant final : public IPlant {
public:
    LinearPlant(double a1, double a2, double b1, double b2);

    void reset(double y0) override;
    double step(double u) override;
    double output() const override;
    std::string name() const override;

    /// Статический коэффициент передачи по постоянному сигналу.
    double staticGain() const;

private:
    double a1_;
    double a2_;
    double b1_;
    double b2_;

    double y_ = 0.0;
    double yPrev_ = 0.0;
    double uPrev_ = 0.0;
};

/**
 * @brief Нелинейный объект с насыщением управляющего воздействия.
 *
 * y(tau + 1) = a * y(tau) + b * sat(u(tau)), sat(u) = clamp(u, uMin, uMax).
 */
class SaturationPlant final : public IPlant {
public:
    SaturationPlant(double a, double b, double uMin, double uMax);

    void reset(double y0) override;
    double step(double u) override;
    double output() const override;
    std::string name() const override;

    static double saturate(double u, double uMin, double uMax);

private:
    double a_;
    double b_;
    double uMin_;
    double uMax_;

    double y_ = 0.0;
};

/**
 * @brief Объект, описанный дифференциальным уравнением 3.6 (метод Эйлера).
 *
 * dy/dt = a * y^3 + b * u,
 * y(tau + 1) = y(tau) + dt * (a * y(tau)^3 + b * u(tau)).
 */
class CubicPlant final : public IPlant {
public:
    CubicPlant(double a, double b, double dt);

    void reset(double y0) override;
    double step(double u) override;
    double output() const override;
    std::string name() const override;

private:
    double a_;
    double b_;
    double dt_;

    double y_ = 0.0;
};
