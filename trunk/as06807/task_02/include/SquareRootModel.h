#pragma once

#include <vector>

#include "model.h"

// Model 2.9 — Square Root Modulated Action:
// y(k+1) = a*y(k) + b*sign(u(k))*sqrt(|u(k)|)
class SquareRootModel : public Model
{
public:
    SquareRootModel(double a, double b);

    std::vector<double> calculate(const std::vector<double>& u) override;

private:
    double a;
    double b;
};
