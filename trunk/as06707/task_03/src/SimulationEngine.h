#pragma once
#include <vector>
#include "IPlant.h"
#include "PIDController.h"

struct SimStep {
    int step;
    double time;
    double w;
    double e;
    double u;
    double y;
    double disturbance;
};

/**
 * @brief Движок симуляции замкнутого контура.
 */
class SimulationEngine {
private:
    IPlant& plant_;
    PIDController& pid_;
    double dt_;
    int step_ = 0;
    double y_;

public:
    explicit SimulationEngine(IPlant& plant, PIDController& pid, double dt = 1.0);

    SimStep do_step(double setpoint, double disturbance = 0.0);
    void reset_engine();

    std::vector<SimStep> run_mode_a(double w, int n, double disturbance = 0.0);

    std::vector<SimStep> run_mode_b(double w, double eps,
                                    int max_steps = 5000,
                                    double disturbance = 0.0,
                                    int stable_samples = 3);

    static std::vector<SimStep> run_open_loop(IPlant& plant,
                                              double u_const,
                                              int n,
                                              double dt = 1.0,
                                              double disturbance = 0.0);
};