#include "Model.h"
#include "LinearModel13.h"
#include "PIDController.h"
#include "Simulation.h"
#include <iostream>
#include <memory>
#include <fstream>

int main() {
    double dt = 0.1; 

    std::unique_ptr<Model> model = std::make_unique<LinearModel13>(0.8, 0.1, 1.0);

    double Kp = 2.0;
    double Ki = 0.1;
    double Kd = 0.05;
    
    PIDController pid(Kp, Ki, Kd, dt, 0.0, 100.0);

    double target_temp = 80.0; 
    SimMode mode = SimMode::CONVERGENCE;
    int fixed_steps = 200;
    double epsilon = 0.05;

    std::cout << "Object: " << model->name() << "\n";
    std::cout << "Running simulation...\n\n";

    auto data = runSimulation(model.get(), pid, target_temp, mode, fixed_steps, epsilon);

    std::ofstream out("sim_data.csv");
    out << "step,target,actual,control,error\n";
    for (const auto& row : data) {
        out << row.step << "," << row.target << "," << row.y 
            << "," << row.u << "," << row.error << "\n";
    }
    out.close();

    std::cout << "\nData saved to sim_data.csv\n";
    return 0;
}