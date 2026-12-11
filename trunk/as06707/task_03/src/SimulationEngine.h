#pragma once
#include <vector>
#include "IPlant.h"
#include "PIDController.h"

struct SimStep {
    int step;
    double w;
    double e;
    double u;
    double y;
};

class SimulationEngine {
private:
    IPlant& plant;
    PIDController& pid;
    int current_step = 0;      
    double current_y = 0.0;    

public:
    SimulationEngine(IPlant& p, PIDController& c);
    SimStep do_step(double setpoint);
    void reset_engine();
    std::vector<SimStep> run_mode_a(double w, int n);
    std::vector<SimStep> run_mode_b(double w, double eps, int max_steps = 5000);
    static std::vector<SimStep> run_open_loop(IPlant& p, double u_const, int n);
};