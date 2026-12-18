#ifndef SIMULATION_H
#define SIMULATION_H

#include "InputSignal.h"
#include "Model.h"
#include <cstddef>
#include <vector>

struct SimulationPoint {
    std::size_t k;
    double t;
    double u;
    double y;
};

inline std::vector<SimulationPoint> runSimulation(Model& model,
                                                   const InputSignal& signal,
                                                   std::size_t steps) {
    std::vector<SimulationPoint> points;
    points.reserve(steps + 1);
    model.reset();
    const double dt = model.timeStep();
    for (std::size_t k = 0; k <= steps; ++k) {
        const double u = signal.valueAt(k);
        points.push_back({k, static_cast<double>(k) * dt, u, model.getOutput()});
        model.nextStep(u, dt);
    }
    return points;
}

#endif
