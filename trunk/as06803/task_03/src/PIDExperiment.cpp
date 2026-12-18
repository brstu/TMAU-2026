#include "Model.h"
#include "PIDController.h"
#include "Simulation.h"
#include "ResponseMetrics.h"

#include <array>
#include <iomanip>
#include <iostream>

/** @brief Parameters of a fixed reproducible PID tuning experiment. */
struct ExperimentCase {
    const char* label;
    const char* csvFile;
    double setpoint;
    double kp;
    double ki;
    double kd;
};

/** @brief Runs a series of experiments for sequential PID tuning and setpoint changes. */
int main() {
    const LinearModel18 model(0.5, 0.2, 0.3, 0.1);
    constexpr std::array<ExperimentCase, 5> cases{{
        {"P", "experiment_p.csv", 1.0, 1.0, 0.0, 0.0},
        {"PI", "experiment_pi.csv", 1.0, 1.0, 0.1, 0.0},
        {"PID", "experiment_pid.csv", 1.0, 1.0, 0.1, 0.01},
        {"PID-low", "experiment_low.csv", 0.5, 1.0, 0.1, 0.01},
        {"PID-high", "experiment_high.csv", 1.5, 1.0, 0.1, 0.01}
    }};

    std::cout << std::fixed << std::setprecision(5)
              << "Mode        Setpoint    Final output  Final error   MAE       RMSE      IAE       Settling step\n";

    for (const auto& experiment : cases) {
        SimulationConfig config;
        config.mode = SimulationMode::FixedSteps;
        config.steps = 400;
        config.deltaT = 0.1;
        config.setpoint = experiment.setpoint;

        PIDController controller(experiment.kp, experiment.ki, experiment.kd, -5.0, 5.0);
        const auto points = runPIDSimulation(model, controller, config);

        const auto metrics = evaluateResponse(points, config.deltaT, 0.05);

        std::cout << std::left << std::setw(12) << experiment.label
                  << std::setw(12) << experiment.setpoint
                  << std::setw(14) << points.back().output
                  << std::setw(14) << metrics.finalAbsoluteError
                  << std::setw(10) << metrics.meanAbsoluteError
                  << std::setw(10) << metrics.rootMeanSquareError
                  << std::setw(10) << metrics.integralAbsoluteError;
        if (metrics.settlingStep.has_value()) {
            std::cout << metrics.settlingStep.value();
        } else {
            std::cout << "not reached";
        }
        std::cout << '\n';

        if (!savePIDCsv(points, model.name(), experiment.csvFile)) {
            std::cerr << "Cannot save experiment data.\n";
            return 1;
        }
    }

    return 0;
}
