#include "PureLinearDecayModel.h"

PureLinearDecayModel::PureLinearDecayModel(double a, double h, double y0)
    : a(a), h(h), y0(y0)
{
}

std::vector<double> PureLinearDecayModel::calculate(const std::vector<double>& u)
{
    std::vector<double> y;
    if (u.empty())
        return y;

    y.resize(u.size());
    y.front() = y0;

    const double decayFactor = 1.0 - h * a;
    for (std::size_t index = 1; index < y.size(); ++index)
        y[index] = y[index - 1] * decayFactor;

    return y;
}
