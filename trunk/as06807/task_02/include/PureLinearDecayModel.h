#pragma once

#include <vector>

#include "model.h"

// Model 3.1 — Pure Linear Decay, явный метод Эйлера:
// y(k+1) = y(k) - h*a*y(k) = (1 - h*a)*y(k)
class PureLinearDecayModel : public Model
{
public:
    explicit PureLinearDecayModel(double a, double h = 1.0, double y0 = 1.0);

    std::vector<double> calculate(const std::vector<double>& u) override;

private:
    double a;
    double h;
    double y0;
};
