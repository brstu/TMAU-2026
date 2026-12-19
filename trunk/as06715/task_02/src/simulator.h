#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "input_signal.h"
#include "model.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

class SimulationException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct SimulationResult {
    std::vector<double> input;
    std::vector<double> output;
};

class Simulator {
public:
    SimulationResult run(const DynamicModel& model, const InputSignal& signal,
                         int steps, double initialValue) const;

    void printTable(const SimulationResult& result) const;

    void saveCsv(const std::filesystem::path& file, const DynamicModel& model,
                 const InputSignal& signal, const SimulationResult& result) const;
};

#endif