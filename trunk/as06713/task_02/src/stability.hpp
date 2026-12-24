#pragma once
#include <iosfwd>
#include "models.hpp"

namespace lab {
struct Stability {
    double root;
    bool stable() const;
    void report(std::ostream& out) const;
};
Stability analyze(const Linear& model);
}
