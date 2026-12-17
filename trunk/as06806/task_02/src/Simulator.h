#pragma once

#include <iosfwd>
#include <stdexcept>
#include <string>
#include <vector>

#include "Model.h"
#include "SignalGenerator.h"

constexpr double kDivergenceLimit = 1e9;

class SimulationDivergenceError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct SimulationPoint {
    int step;
    double u;
    double y;
};

class Simulator {
public:
    static std::vector<SimulationPoint> run(Model& model, const ISignalSource& source, int steps);

    static void writeCsv(
        std::ostream& out,
        const std::vector<SimulationPoint>& points,
        const std::string& modelCsvName,
        const std::string& signalCsvName
    );
};
