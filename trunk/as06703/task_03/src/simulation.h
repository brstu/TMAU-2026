/**
 * @file simulation.h
 * @brief Замкнутая симуляция объекта с ПИД-регулятором.
 */

#ifndef SIMULATION_H
#define SIMULATION_H

#include "models.h"
#include "pid.h"

#include <string>
#include <vector>

enum class SimulationMode {
    FixedSteps = 1,
    UntilError = 2
};

struct SimulationRequest {
    SimulationMode mode = SimulationMode::FixedSteps;
    int fixedSteps = 20;
    double epsilon = 1e-3;
    int maxSteps = 10000;
    double setpoint = 1.0;
    double dt = 0.1;
    double initialY = 0.0;
};

struct SimulationRecord {
    int step;
    double time;
    double setpoint;
    double error;
    double control;
    double output;
};

std::vector<SimulationRecord> runClosedLoop(
    const Model& model,
    PIDController& pid,
    const SimulationRequest& request
);

void printTable(const std::vector<SimulationRecord>& rows);

bool saveCsv(
    const std::vector<SimulationRecord>& rows,
    const std::string& fileName
);

#endif