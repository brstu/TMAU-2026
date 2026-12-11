#include "SimulationEngine.h"
#include <cmath>

SimulationEngine::SimulationEngine(IPlant& p, PIDController& c) 
    : plant(p), pid(c), current_step(0), current_y(0) {
    current_y = plant.get_output();
}

SimStep SimulationEngine::do_step(double setpoint) {
    double e = setpoint - current_y;
    double u = pid.compute(setpoint, current_y);
    current_y = plant.update(u);
    
    return SimStep{current_step++, setpoint, e, u, current_y};
}

void SimulationEngine::reset_engine() {
    plant.reset(0.0);
    pid.reset();
    current_step = 0;
    current_y = plant.get_output();
}

std::vector<SimStep> SimulationEngine::run_mode_a(double w, int n) {
    std::vector<SimStep> hist;
    for (int i = 0; i < n; ++i) hist.push_back(do_step(w));
    return hist;
}

std::vector<SimStep> SimulationEngine::run_mode_b(double w, double eps, int max_steps) {
    std::vector<SimStep> hist;
    int stable_count = 0;
    for (int i = 0; i < max_steps; ++i) {
        SimStep s = do_step(w);
        hist.push_back(s);
        
        if (std::abs(s.e) < eps) stable_count++;
        else stable_count = 0;
        
        if (stable_count >= 3) break; // 3 шага подряд удовлетворяют условию
    }
    return hist;
}

std::vector<SimStep> SimulationEngine::run_open_loop(IPlant& p, double u_const, int n) {
    std::vector<SimStep> hist;
    p.reset(0.0);
    for (int i = 0; i < n; ++i) {
        double y = p.update(u_const);
        hist.push_back(SimStep{i, u_const, 0.0, u_const, y});
    }
    return hist;
}