#include "stability.hpp"
#include <cmath>
#include <iomanip>
#include <limits>
#include <ostream>

namespace lab {
Stability analyze(const Linear& model) {
    // При u = 0 имеем y[k+1] = a1*y[k], поэтому z - a1 = 0.
    return {model.a1};
}

bool Stability::stable() const {
    return std::abs(root) < 1;
}

void Stability::report(std::ostream& out) const {
    const auto precision = out.precision();
    out << "Корень z = " << std::setprecision(std::numeric_limits<double>::max_digits10)
        << root << std::setprecision(precision) << ". ";
    if (stable()) {
        out << "Свободный процесс затухает.\n";
    } else if (std::abs(root) == 1) {
        out << "Предупреждение: граница устойчивости, колебания или постоянное отклонение.\n";
    } else {
        out << "Предупреждение: система неустойчива, отклонения растут.\n";
    }
}
}
