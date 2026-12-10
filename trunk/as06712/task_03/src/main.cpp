#include "Model.h"
#include "ODE37.h"
#include "LinearModel13.h"
#include "NonlinearModel26.h"
#include "PIDController.h"
#include "Simulation.h"
#include <iostream>
#include <memory>
#include <fstream>

int main() {
    // Шаг времени (dt) должен совпадать у модели и у ПИД-регулятора
    double dt = 0.1; 

    // 1. Выбор объекта управления (раскомментируй нужную строку)
    
    // std::unique_ptr<Model> model = std::make_unique<LinearModel13>(0.5, 0.2, 1.0); 
    std::unique_ptr<Model> model = std::make_unique<ODE37>(0.5, 1.0, dt);
    // std::unique_ptr<Model> model = std::make_unique<NonlinearModel26>(0.1, 0.05, 1.0);

    // 2. Настройка ПИД
    double Kp = 2.0, Ki = 0.5, Kd = 0.1;
    PIDController pid(Kp, Ki, Kd, dt, 0.0, 100.0);

    // 3. Параметры симуляции
    double target_temp = 80.0;
    SimMode mode = SimMode::CONVERGENCE; // Режим Б
    int fixed_steps = 100;
    double epsilon = 0.05;

    std::cout << "Object: " << model->name() << "\n";
    std::cout << "Running simulation...\n\n";

    // 4. Запуск (убрали dt, так как он уже внутри модели)
    auto data = runSimulation(model.get(), pid, target_temp, mode, fixed_steps, epsilon);

    // 5. Экспорт в CSV для графика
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