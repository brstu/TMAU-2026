#pragma once
#include <vector>
#include "IPlant.h"
#include "PIDController.h"

struct SimStep {
    int step;
    double w, e, u, y;
};

/**
 * @brief Движок симуляции замкнутого контура.
 */
class SimulationEngine {
private:
    IPlant& plant;
    PIDController& pid;
    int current_step;
    double current_y;

public:
    SimulationEngine(IPlant& p, PIDController& c);
    
    SimStep do_step(double setpoint);
    void reset_engine();
    
    /** @brief Режим А: фиксированное число шагов. */
    std::vector<SimStep> run_mode_a(double w, int n);
    
    /** @brief Режим Б: до достижения ошибки eps. */
    std::vector<SimStep> run_mode_b(double w, double eps, int max_steps = 5000);
    
    /** @brief Открытый контур (без ПИД). */
    static std::vector<SimStep> run_open_loop(IPlant& p, double u_const, int n);
};