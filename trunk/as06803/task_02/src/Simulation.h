#ifndef SIMULATION_H
#define SIMULATION_H

#include "Model.h"

#include <string>
#include <vector>

struct SimulationPoint {
    int tau;
    double input;
    double output;
};

std::vector<SimulationPoint> runSimulation(const Model& model,
                                           InputSignal signal,
                                           int n,
                                           double y0,
                                           double amplitude,
                                           double deltaT);

bool saveCsv(const std::vector<SimulationPoint>& points,
             const std::string& modelName,
             const std::string& signalName,
             const std::string& fileName);

#endif
