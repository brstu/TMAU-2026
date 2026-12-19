#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "model.h"
#include "pid_controller.h"

#include <filesystem>
#include <vector>

struct SimulationPoint {
    int    tau;
    double setpoint;
    double error;
    double control;
    double output;
    double openLoop;
};

struct SimulationResult {
    std::vector<SimulationPoint> points;
    double kp = 0.0;
    double ki = 0.0;
    double kd = 0.0;
    double dt = 1.0;
};

struct SimulationConfig {
    int    maxSteps         = 50;
    double setpoint         = 1.0;
    double initialValue     = 0.0;
    double dt               = 1.0;

    bool   stopOnError      = false;
    double errorTolerance   = 0.01;
    int    consecutiveSteps = 3;
};

class Simulator {
public:
    SimulationResult run(const DynamicModel& model,
                         PIDController pid,
                         const SimulationConfig& config) const;

    void printTable(const SimulationResult& result) const;

    void saveCsv(const std::filesystem::path& file,
                 const DynamicModel& model,
                 const SimulationResult& result) const;
};

#endif