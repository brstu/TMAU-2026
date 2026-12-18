#include "Simulation.h"

#include <cmath>
#include <fstream>
#include <iomanip>

std::vector<Sample> simulate(const Model& model, InputKind kind, int steps, double y0, double amplitude) {
    const std::vector<double> input = buildInput(kind, steps, amplitude);

    std::vector<Sample> samples;
    samples.reserve(input.size());
    double y = y0;
    samples.push_back({0, input[0], y});
    for (int tau = 0; tau < steps; ++tau) {
        const double next = model.nextStep(y, input[static_cast<std::size_t>(tau)]);
        if (!std::isfinite(next)) break;
        y = next;
        samples.push_back({tau + 1, input[static_cast<std::size_t>(tau) + 1], y});
    }
    return samples;
}

bool reportStability(const Model& model, std::ostream& out) {
    const bool stable = model.isStable();
    out << "  Устойчивость: " << model.stabilityInfo() << "\n";
    if (!stable) {
        out << "  *** ПРЕДУПРЕЖДЕНИЕ: система неустойчива или находится на границе устойчивости"
               " — процесс может расходиться! ***\n";
    }
    return stable;
}

void printTable(const std::vector<Sample>& samples, std::ostream& out) {
    out << "  " << std::setw(6) << "tau" << " | " << std::setw(14) << "u" << " | " << std::setw(16)
        << "y" << "\n"
        << "  -------+----------------+-----------------\n";
    for (const Sample& s : samples) {
        out << "  " << std::setw(6) << s.tau << " | " << std::setw(14) << std::setprecision(6)
            << s.input << " | " << std::setw(16) << std::setprecision(8) << s.output << "\n";
    }
}

bool saveCsv(const std::vector<Sample>& samples, const std::string& path) {
    std::ofstream file(path);
    if (!file) return false;
    file << "tau,u,y\n" << std::setprecision(12);
    for (const Sample& s : samples) file << s.tau << ',' << s.input << ',' << s.output << '\n';
    return static_cast<bool>(file);
}
