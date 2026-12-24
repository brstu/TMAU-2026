#pragma once
#include "models.hpp"
#include <functional>
#include "stability.hpp"
#include <cmath>
#include <ostream>

namespace lab {
enum class Mode { step = 1, impulse, harmonic };
using Signal = std::function<double(int)>;
Signal makeSignal(Mode mode, double level);

struct Sample {
    int k;
    double time;
    double input;
    double output;
};
template<typename Input, typename Output>
bool simulate(const Model& model, int steps, double initial, const Input& signal,
              const Output& record, std::ostream& messages) {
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
int console(std::istream& in, std::ostream& screen, std::ostream& csv);
}
