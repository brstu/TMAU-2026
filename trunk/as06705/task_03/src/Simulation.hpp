#pragma once
#include "IPlant.hpp"
#include "PIDController.hpp"
#include <cstddef>
#include <vector>

struct SimulationConfig {
    double setpoint=1.0;
    double disturbance=0.0;
    double dt=0.01;
    std::size_t steps=500;
    bool stopOnTolerance=false;
    double tolerance=0.01;
    std::size_t stableSamples=10;
    std::size_t maxSteps=10000;
};

struct Sample {
    std::size_t k{};
    double time{};
    double setpoint{};
    double output{};
    double error{};
    double control{};
};

class Simulation {
public:
    Simulation(IPlant& plant, PIDController& controller);
    std::vector<Sample> run(const SimulationConfig& config);
private:
    IPlant& plant_;
    PIDController& controller_;
};