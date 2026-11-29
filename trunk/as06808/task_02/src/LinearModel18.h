#pragma once

#include "IModel.h"

/**
 * @brief Линейная дискретная модель 1.8 (обобщённая авторегрессионная).
 *
 * y(tau + 1) = a1 * y(tau) + a2 * y(tau - 1) + b1 * u(tau) + b2 * u(tau - 1)
 */
class LinearModel18 final : public IModel {
public:
    LinearModel18(double a1, double a2, double b1, double b2);

    double nextY(double yCurr, double yPrev, double u, double uPrev) const override;
    std::string title() const override;
    std::vector<double> characteristicPolynomial() const override;
    std::string characteristicEquation() const override;

    double a1() const { return a1_; }
    double a2() const { return a2_; }
    double b1() const { return b1_; }
    double b2() const { return b2_; }

private:
    double a1_;
    double a2_;
    double b1_;
    double b2_;
};
