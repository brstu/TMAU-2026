#include "simulation.h"

#include "impact.h"

#include <utility>

Simulation::Simulation(int stepCount, InputType signalType,
                       std::string modelLabel,
                       std::unique_ptr<Model> modelInstance)
    : stepCount_(stepCount),
      signalType_(signalType),
      modelLabel_(std::move(modelLabel)),
      modelInstance_(std::move(modelInstance))
{
}

SimulationResult Simulation::run() const
{
    SimulationResult outcome;
    outcome.modelName = modelLabel_;
    outcome.type = signalType_;
    outcome.u = getInput(stepCount_, signalType_);
    outcome.y = modelInstance_->calculate(outcome.u);
    return outcome;
}
