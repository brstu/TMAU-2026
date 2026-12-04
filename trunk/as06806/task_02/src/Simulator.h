#pragma once

#include <iosfwd>
#include <string>
#include <vector>

#include "Model.h"
#include "SignalGenerator.h"

constexpr double kDivergenceLimit = 1e9;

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
