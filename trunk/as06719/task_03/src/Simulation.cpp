#include "Simulation.h"

#include <stdexcept>
#include <cmath>

// ==========================================
// Конструктор Simulation
// ==========================================

Simulation::Simulation(
    PIDController& pid,
    Model& plant,
    Model& openLoopPlant,
    double timeStep
)
    : controller(pid),
      model(plant),
      openLoopModel(openLoopPlant),
      dt(timeStep)
{
    if (dt <= 0.0) {
        throw std::invalid_argument(
            "Шаг времени должен быть больше нуля"
        );
    }
}

// ==========================================
// Режим A: фиксированное количество шагов
// ==========================================

SimulationResult Simulation::runFixed(
    double setpoint,
    int steps,
    double initialValue
)
{
    if (steps <= 0) {
        throw std::invalid_argument(
            "Количество шагов должно быть больше нуля"
        );
    }

    SimulationResult result;

    controller.reset();
    model.reset(initialValue);
    openLoopModel.reset(initialValue);

    for (int i = 0; i < steps; ++i) {

        double currentOutput = model.getOutput();

        double control = controller.calculate(
            setpoint,
            currentOutput
        );

        double newOutput = model.step(control, dt);

        // Реакция объекта без PID:
        // на вход подаётся постоянное воздействие 1.0
        double openLoopOutput = openLoopModel.step(1.0, dt);

        result.time.push_back((i + 1) * dt);
        result.setpoint.push_back(setpoint);
        result.output.push_back(newOutput);
        result.openLoopOutput.push_back(openLoopOutput);
        result.error.push_back(setpoint - newOutput);
        result.control.push_back(control);
    }

    return result;
}

// ==========================================
// Режим B: до достижения заданной точности
// ==========================================

SimulationResult Simulation::runUntil(
    double setpoint,
    double epsilon,
    int maxSteps,
    double initialValue
)
{
    if (epsilon <= 0.0 || maxSteps <= 0) {
        throw std::invalid_argument(
            "Точность и максимальное количество шагов "
            "должны быть больше нуля"
        );
    }

    SimulationResult result;

    controller.reset();
    model.reset(initialValue);
    openLoopModel.reset(initialValue);

    for (int i = 0; i < maxSteps; ++i) {

        double currentOutput = model.getOutput();

        double control = controller.calculate(
            setpoint,
            currentOutput
        );

        double newOutput = model.step(control, dt);

        // Реакция объекта без PID
        double openLoopOutput = openLoopModel.step(1.0, dt);

        result.time.push_back((i + 1) * dt);
        result.setpoint.push_back(setpoint);
        result.output.push_back(newOutput);
        result.openLoopOutput.push_back(openLoopOutput);
        result.error.push_back(setpoint - newOutput);
        result.control.push_back(control);

        if (std::abs(setpoint - newOutput) <= epsilon) {
            result.toleranceReached = true;
            break;
        }
    }

    return result;
}