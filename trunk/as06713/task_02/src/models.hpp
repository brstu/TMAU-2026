#pragma once
#include <variant>

namespace lab {
struct Linear {
    double a1, b1, b2;
    double next(double y, double u, double delayed) const;
};
struct Logarithmic {
    double a, b;
    double next(double y, double u) const;
};
struct Decay {
    double a1, a2, b, dt;
    double next(double y, double u) const;
};
using Model = std::variant<Linear, Logarithmic, Decay>;
}
