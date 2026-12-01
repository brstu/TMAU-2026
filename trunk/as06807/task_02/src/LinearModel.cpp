#include "LinearModel.h"

namespace
{
double lagged(const std::vector<double>& samples, std::size_t index,
              std::size_t delay)
{
    return index >= delay ? samples[index - delay] : 0.0;
}
} // namespace

LinearModel::LinearModel(double a, double b1, double b2, double b3)
    : a(a), b1(b1), b2(b2), b3(b3)
{
}

std::vector<double> LinearModel::calculate(const std::vector<double>& u)
{
    std::vector<double> response(u.size(), 0.0);

    for (std::size_t index = 0; index < u.size(); ++index)
    {
        const double previousOutput = lagged(response, index, 1);
        const double inputNow = u[index];
        const double inputBefore = lagged(u, index, 1);
        const double inputEarlier = lagged(u, index, 2);

        response[index] = a * previousOutput
                        + b1 * inputNow
                        + b2 * inputBefore
                        + b3 * inputEarlier;
    }

    return response;
}

std::vector<std::complex<double>> LinearModel::characteristicRoots() const
{
    std::vector<std::complex<double>> roots;
    roots.emplace_back(a, 0.0);
    return roots;
}
