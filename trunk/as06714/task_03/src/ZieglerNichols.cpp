/**
 * @file ZieglerNichols.cpp
 * @brief Поиск критического коэффициента и правила Зиглера–Никольса.
 */
#include "ZieglerNichols.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "ClosedLoop.h"

namespace {

    /// Выход контура с П-регулятором без ограничений
    template <typename Factory>
    std::vector<double> runProportional(const Factory& factory, double kp,
                                        double setpoint, double dt, int steps) {
        auto plant = factory();
        PIDController pid(PidGains{ kp, 0.0, 0.0 }, dt);
        SimConfig config;
        config.steps = steps;
        const SimResult result = simulateClosedLoop(*plant, pid, setpoint, config);
        std::vector<double> y;
        y.reserve(result.samples.size());
        for (const auto& s : result.samples) {
            y.push_back(s.y);
        }
        return y;
    }

    double swing(const std::vector<double>& y, size_t from, size_t to) {
        const auto [lo, hi] = std::minmax_element(y.begin() + static_cast<std::ptrdiff_t>(from),
                                                  y.begin() + static_cast<std::ptrdiff_t>(to));
        return *hi - *lo;
    }

    /// Период колебаний по числу пересечений среднего уровня на последней четверти
    double oscillationPeriod(const std::vector<double>& y, double dt) {
        const size_t from = y.size() * 3 / 4;
        double mean = 0.0;
        for (size_t i = from; i < y.size(); ++i) {
            mean += y[i];
        }
        mean /= static_cast<double>(y.size() - from);

        int crossings = 0;
        size_t first = 0;
        size_t last = 0;
        for (size_t i = from + 1; i < y.size(); ++i) {
            if ((y[i - 1] >= mean) != (y[i] >= mean)) {
                if (crossings == 0) {
                    first = i;
                }
                last = i;
                ++crossings;
            }
        }
        if (crossings < 2) {
            return 0.0;
        }
        // между соседними пересечениями проходит половина периода
        return 2.0 * static_cast<double>(last - first) / (crossings - 1) * dt;
    }

} // namespace

bool isSustained(const PlantFactory& factory, double kp, double setpoint, double dt,
                 int steps) {
    const auto y = runProportional(factory, kp, setpoint, dt, std::max(steps, 8));
    for (double v : y) {
        if (!std::isfinite(v) || std::fabs(v) > 1e9) {
            return true; // расходящийся процесс
        }
    }
    const size_t n = y.size();
    const double previous = swing(y, n / 2, n * 3 / 4);
    const double last = swing(y, n * 3 / 4, n);
    const double floor = 1e-9 * std::max(1.0, std::fabs(setpoint));
    return last > floor && last >= 0.9 * previous;
}

UltimateParams findUltimateGain(const PlantFactory& factory, double setpoint, double dt,
                                double kpMax, int steps) {
    UltimateParams result;
    double low = 0.0;
    double high = 0.01;
    while (!isSustained(factory, high, setpoint, dt, steps)) {
        low = high;
        high *= 2.0;
        if (high > kpMax) {
            return result;
        }
    }
    for (int i = 0; i < 60; ++i) {
        if (high - low <= 1e-6 * high) {
            break; // граница найдена с нужной точностью
        }
        const double mid = 0.5 * (low + high);
        if (isSustained(factory, mid, setpoint, dt, steps)) {
            high = mid;
        } else {
            low = mid;
        }
    }
    result.found = true;
    result.ku = high;
    result.tu = oscillationPeriod(runProportional(factory, high, setpoint, dt, steps), dt);
    return result;
}

PidGains zieglerNicholsGains(const UltimateParams& ultimate, ZnType type) {
    PidGains g;
    const double ku = ultimate.ku;
    const double tu = ultimate.tu;
    switch (type) {
    case ZnType::P:
        g.kp = 0.5 * ku;
        break;
    case ZnType::PI:
        g.kp = 0.45 * ku;
        g.ki = (tu > 0.0) ? 0.54 * ku / tu : 0.0;
        break;
    default:
        g.kp = 0.6 * ku;
        g.ki = (tu > 0.0) ? 1.2 * ku / tu : 0.0;
        g.kd = 0.075 * ku * tu;
        break;
    }
    return g;
}
