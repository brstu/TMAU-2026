#include "Simulation.h"
#include <cmath>
#include <iostream>
#include <iomanip>

std::vector<DataRow> runSimulation(Model* model, PIDController& pid, 
                                   double target, SimMode mode, 
                                   int limit_steps, double epsilon) {
    std::vector<DataRow> results;
    
    model->reset();
    pid.reset();

    double y = model->step(0.0); 
    double u = 0.0;
    int k = 0;

    results.push_back({k, target, y, u, target - y});

    while (k < limit_steps) {
        // ИСПРАВЛЕНИЕ ЗДЕСЬ: объявляем 'e' прямо внутри if
        if (double e = target - y; mode == SimMode::CONVERGENCE && std::abs(e) < epsilon && k > 0) {
            break;
        }

        u = pid.update(target, y);
        y = model->step(u); 
        k++;

        double current_error = target - y;
        results.push_back({k, target, y, u, current_error});
    }

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "---------------------------------------------------------\n";
    std::cout << "|   Step   |  Target  |  Actual  |  Control |   Error   |\n";
    std::cout << "---------------------------------------------------------\n";
    for (const auto& row : results) {
        std::cout << "| " << std::setw(8) << row.step
                  << " | " << std::setw(8) << row.target
                  << " | " << std::setw(8) << row.y
                  << " | " << std::setw(8) << row.u
                  << " | " << std::setw(9) << row.error << " |\n";
    }
    std::cout << "---------------------------------------------------------\n";

    return results;
}