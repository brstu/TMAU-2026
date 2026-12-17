#pragma once

#include <complex>
#include <vector>

#include "model.h"

// Model 1.7 — линейная дискретная модель:
// y(k+1) = a*y(k) + b1*u(k) + b2*u(k-1) + b3*u(k-2)
class LinearModel : public Model
{
public:
    LinearModel(double a, double b1, double b2, double b3);

    std::vector<double> calculate(const std::vector<double>& u) override;

    // Однородное уравнение y(k+1) = a*y(k) даёт корень z = a.
    std::vector<std::complex<double>> characteristicRoots() const override;

private:
    double a;
    double b1;
    double b2;
    double b3;
};
