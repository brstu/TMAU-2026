#include "simulation.hpp"
#include "stability.hpp"
#include <cmath>
#include <ostream>
#include <stdexcept>

namespace lab {
Signal makeSignal(Mode mode, double level) {
    switch (mode) {
    case Mode::step: return [level](int) { return level; };
    case Mode::impulse: return [](int k) { return k == 0 ? 1.0 : 0.0; };
    case Mode::harmonic: return [](int k) { return std::sin(k); };
    }
    throw std::invalid_argument("Unknown signal");
}

}
