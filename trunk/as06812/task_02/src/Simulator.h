#pragma once

#include "Model.h"
#include "InputSignal.h"
#include <string>
#include <vector>

struct SimulationResult
{
    std::vector<double> inputs;
    std::vector<double> outputs;
    int steps;
};

class Simulator
{
public:
    explicit Simulator(int steps_val);

    SimulationResult run(Model& model, const ISignalSource& signal) const;
    void printTable(const SimulationResult& result) const;
    void exportCSV(const SimulationResult& result, const std::string& filePath) const;

    int getSteps() const;

private:
    int steps;
};