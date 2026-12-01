#include "SquareRootModel.h"

#include <cmath>

SquareRootModel::SquareRootModel(double a, double b)
    : a(a), b(b)
{
}

std::vector<double> SquareRootModel::calculate(const std::vector<double>& u)
{
    std::vector<double> y(u.size(), 0.0);

    for (std::size_t index = 0; index < u.size(); ++index)
    {
        const double previousOutput = index == 0 ? 0.0 : y[index - 1];
        const double magnitude = std::sqrt(std::abs(u[index]));
        const double signedMagnitude = std::copysign(magnitude, u[index]);

        y[index] = a * previousOutput + b * signedMagnitude;
    }

    return y;
}
