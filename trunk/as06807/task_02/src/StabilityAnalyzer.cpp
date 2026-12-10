#include "StabilityAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <stdexcept>

StabilityResult analyzeRoots(const std::vector<std::complex<double>>& roots,
                             double tolerance)
{
    if (tolerance < 0.0)
        throw std::invalid_argument("tolerance must be non-negative");
    if (roots.empty())
        throw std::invalid_argument("roots must not be empty");

    StabilityResult result;
    result.roots = roots;

    for (const auto& z : roots)
    {
        const double magnitude = std::abs(z);
        if (!std::isfinite(magnitude))
            throw std::invalid_argument("root magnitude must be finite");
        result.maxMagnitude = std::max(result.maxMagnitude, magnitude);
    }

    if (result.maxMagnitude > 1.0 + tolerance)
        result.status = StabilityStatus::Unstable;
    else if (std::abs(result.maxMagnitude - 1.0) <= tolerance)
        result.status = StabilityStatus::Marginal;
    else
        result.status = StabilityStatus::Stable;

    return result;
}

std::string stabilityWarning(const StabilityResult& result)
{
    if (result.status == StabilityStatus::Stable)
        return {};

    std::ostringstream out;
    if (result.status == StabilityStatus::Marginal)
        out << "Warning: the system is on the stability boundary (|z| = 1). "
               "The free response does not decay.";
    else
        out << "Warning: the system is unstable (|z| > 1). "
               "The process will diverge.";

    out << " Roots: ";
    for (std::size_t i = 0; i < result.roots.size(); ++i)
    {
        if (i != 0)
            out << ", ";
        out << "z" << (i + 1) << " = " << result.roots[i];
    }
    out << "; max|z| = " << result.maxMagnitude;

    return out.str();
}
