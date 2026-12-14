#include "Simulation.h"

#include <fstream>
#include <iomanip>
#include <locale>

#include <cstddef>

std::vector<SimulationPoint> runSimulation(const Model& model,
                                           InputSignal signal,
                                           int n,
                                           double y0,
                                           double amplitude,
                                           double deltaT) {
    std::vector<SimulationPoint> points;
    points.reserve(static_cast<std::size_t>(n) + 1);

    double yCurrent = y0;
    double yPrevious = 0.0;
    points.push_back({0, getInputValue(signal, 0, amplitude), yCurrent});

    for (int tau = 0; tau < n; ++tau) {
        const double uCurrent = getInputValue(signal, tau, amplitude);
        const double uPrevious = tau > 0
            ? getInputValue(signal, tau - 1, amplitude)
            : 0.0;

        const double yNext = model.nextStep(
            yCurrent, yPrevious, uCurrent, uPrevious, deltaT
        );

        yPrevious = yCurrent;
        yCurrent = yNext;
        points.push_back({tau + 1, getInputValue(signal, tau + 1, amplitude), yCurrent});
    }

    return points;
}

bool saveCsv(const std::vector<SimulationPoint>& points,
             const std::string& modelName,
             const std::string& signalName,
             const std::string& fileName) {
    std::ofstream file(fileName.c_str(), std::ios::binary);
    if (!file) {
        return false;
    }

    file << "\xEF\xBB\xBF";
    file.imbue(std::locale::classic());
    file << "model,signal,tau,u_tau,y_tau\n";
    file << std::setprecision(12);

    for (const SimulationPoint& point : points) {
        file << '"' << modelName << "\",\"" << signalName << "\","
             << point.tau << ',' << point.input << ',' << point.output << '\n';
    }

    return static_cast<bool>(file);
}
