#pragma once
#include <variant>

namespace lab {
struct Linear {
    double a1;
    double b1;
    double b2;
    double next(double y, double u, double delayed) const;
};
struct Logarithmic {
    double a;
    double b;
    double next(double y, double u) const;
};
struct Decay {
    double a1;
    double a2;
    double b;
    double dt;
    double next(double y, double u) const;
};
using Model = std::variant<Linear, Logarithmic, Decay>;
}
