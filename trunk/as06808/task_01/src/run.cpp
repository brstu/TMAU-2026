#include "run.hpp"

std::vector<Point> simulate(Model& model, Signal signal, int steps, double y0) {
    std::vector<Point> table;
    if (steps <= 0) {
        return table;
    }

    table.reserve(static_cast<std::size_t>(steps));
    model.reset(y0);

    for (int tau = 0; tau < steps; ++tau) {
        const double u = signalAt(signal, tau);
        const double y = model.advance(u);
        table.push_back(Point{tau, u, y});
    }

    return table;
}
