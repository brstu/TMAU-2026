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

bool simulate(const Model& model, int steps, double initial, const Signal& signal,
              const Recorder& record, std::ostream& messages) {
    const auto* linear = std::get_if<Linear>(&model);
    const auto* nonlinear = std::get_if<Logarithmic>(&model);
    const auto* decay = std::get_if<Decay>(&model);
    if (linear) {
        analyze(*linear).report(messages);
    }
    const double interval = decay ? decay->dt : 1.0;
    double y = initial;
    double previous = 0.0;
    double delayed = 0.0;
    for (int k = 0; k <= steps; ++k) {
        const double u = signal(k);
        if (!std::isfinite(y) || !std::isfinite(u)) {
            messages << "Расчёт остановлен на шаге " << k << ": переполнение или неверный сигнал.\n";
            return false;
        }
        record({k, k * interval, u, y});
        if (k == steps) {
            break;
        }
        if (linear) {
            y = linear->next(y, u, delayed);
            // Сдвигаем окно только после использования u[k-2].
            delayed = previous;
            previous = u;
        } else if (nonlinear) {
            y = nonlinear->next(y, u);
        } else {
            y = decay->next(y, u);
        }
    }
    return true;
}
}
