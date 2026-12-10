#ifndef TASK02_SIMULATION_HPP
#define TASK02_SIMULATION_HPP

#include <memory>
#include <string>

#include "InputType.h"
#include "SimulationResult.h"
#include "model.h"

// Связывает модель, входное воздействие и число шагов расчёта.
class Simulation
{
public:
    Simulation(int stepCount, InputType signalType,
               std::string modelLabel, std::unique_ptr<Model> modelInstance);

    [[nodiscard]] SimulationResult run() const;

private:
    int stepCount_;
    InputType signalType_;
    std::string modelLabel_;
    std::unique_ptr<Model> modelInstance_;
};

#endif // TASK02_SIMULATION_HPP
