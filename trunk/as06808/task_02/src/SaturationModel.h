#pragma once

#include "IModel.h"

/**
 * @brief Нелинейная модель с насыщением исполнительного механизма.
 *
 * y(tau + 1) = a * y(tau) + b * sat(u(tau)),
 * где sat(u) ограничивает вход интервалом [uMin, uMax].
 */
class SaturationModel final : public IModel {
public:
    SaturationModel(double a, double b, double uMin, double uMax);

    double nextY(double yCurr, double yPrev, double u, double uPrev) const override;
    std::string title() const override;

    /// Функция насыщения: sat(u) = clamp(u, uMin, uMax).
    static double saturate(double u, double uMin, double uMax);

    double a() const { return a_; }
    double b() const { return b_; }
    double uMin() const { return uMin_; }
    double uMax() const { return uMax_; }

private:
    double a_;
    double b_;
    double uMin_;
    double uMax_;
};
