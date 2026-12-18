#include "Simulator.h"

Simulator::Simulator(const IModel& model, SignalType signal, double y0)
    : model_(model), signal_(signal), y0_(y0) {}

std::vector<Sample> Simulator::run(std::size_t steps) const {
    std::vector<Sample> samples;
    samples.reserve(steps);

    double y = y0_;
    double yPrev = y0_;
    double uPrev = 0.0;

    for (std::size_t tau = 0; tau < steps; ++tau) {
        const double u = SignalGenerator::value(signal_, tau);
        const double yNext = model_.nextY(y, yPrev, u, uPrev);

        samples.push_back(Sample{tau, u, yNext});

        yPrev = y;
        y = yNext;
        uPrev = u;
    }

    return samples;
}
